#include "MyERP/Business/BusinessService.h"
#include "MyERP/Core/Utils.h"
#include <filesystem>

namespace fs = std::filesystem;

namespace MyERP::Business {

BusinessService::BusinessService(Data::Database& db, Inventory::InventoryService& inv,
                                 Sales::SalesService& sales, Accounting::AccountingService& acc)
    : m_db(db), m_inventory(inv), m_sales(sales), m_accounting(acc) {}

std::vector<Core::Supplier> BusinessService::ListSuppliers(const std::string& filter) {
    std::vector<Core::Supplier> out;
    std::string sql =
        "SELECT id, code, company_name, contact_name, email, phone, address, postal_code, city, country, siret, payment_terms, notes, created_at FROM Suppliers ";
    if (!filter.empty()) sql += "WHERE LOWER(company_name) LIKE ? OR LOWER(code) LIKE ? ";
    sql += "ORDER BY company_name;";
    Data::Statement st(m_db.Raw(), sql);
    if (!filter.empty()) {
        std::string pat = "%" + Core::Utils::ToLowerUtf8(filter) + "%";
        st.BindText(1, pat); st.BindText(2, pat);
    }
    while (st.Step()) {
        Core::Supplier s;
        s.id = st.ColInt64(0); s.code = st.ColText(1); s.companyName = st.ColText(2);
        s.contactName = st.ColText(3); s.email = st.ColText(4); s.phone = st.ColText(5);
        s.address = st.ColText(6); s.postalCode = st.ColText(7); s.city = st.ColText(8);
        s.country = st.ColText(9); s.siret = st.ColText(10); s.paymentTerms = st.ColText(11);
        s.notes = st.ColText(12); s.createdAt = st.ColText(13);
        out.push_back(std::move(s));
    }
    return out;
}

Core::Result<int64_t> BusinessService::CreateSupplier(const Core::Supplier& s, const std::string& username) {
    if (s.companyName.empty()) return Core::Result<int64_t>::Failure("Nom du fournisseur requis.");
    std::string code = s.code;
    if (code.empty()) {
        Data::Statement cnt(m_db.Raw(), "SELECT COUNT(*) + 1 FROM Suppliers;");
        int n = cnt.Step() ? cnt.ColInt(0) : 1;
        char buf[32]{}; snprintf(buf, sizeof(buf), "FRN-%03d", n);
        code = buf;
    }
    Data::Statement st(m_db.Raw(),
        "INSERT INTO Suppliers(code, company_name, contact_name, email, phone, address, postal_code, city, country, siret, payment_terms, notes, created_at) "
        "VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?);");
    st.BindText(1, code); st.BindText(2, s.companyName); st.BindText(3, s.contactName);
    st.BindText(4, s.email); st.BindText(5, s.phone); st.BindText(6, s.address);
    st.BindText(7, s.postalCode); st.BindText(8, s.city);
    st.BindText(9, s.country.empty() ? "France" : s.country);
    st.BindText(10, s.siret); st.BindText(11, s.paymentTerms);
    st.BindText(12, s.notes); st.BindText(13, Core::Utils::CurrentDateISO());
    if (!st.ExecDone()) return Core::Result<int64_t>::Failure(m_db.LastError());
    int64_t id = m_db.LastInsertRowId();
    m_db.LogActivity(username, "Achats", "Création fournisseur", code + " - " + s.companyName);
    return Core::Result<int64_t>::Success(id);
}

Core::VoidResult BusinessService::DeleteSupplier(int64_t id, const std::string& username) {
    Data::Statement st(m_db.Raw(), "DELETE FROM Suppliers WHERE id=?;");
    st.BindInt64(1, id);
    if (!st.ExecDone()) return Core::VoidResult::Failure("Fournisseur lié à des commandes existantes.");
    m_db.LogActivity(username, "Achats", "Suppression fournisseur", "ID " + std::to_string(id));
    return Core::VoidResult::Success();
}

std::vector<Core::PurchaseOrder> BusinessService::ListPurchaseOrders() {
    std::vector<Core::PurchaseOrder> out;
    Data::Statement st(m_db.Raw(),
        "SELECT po.id, po.number, po.supplier_id, s.company_name, po.order_date, po.expected_date, po.status, po.total_ht, po.total_vat, po.total_ttc, po.notes "
        "FROM PurchaseOrders po JOIN Suppliers s ON s.id = po.supplier_id ORDER BY po.id DESC;");
    while (st.Step()) {
        Core::PurchaseOrder p;
        p.id = st.ColInt64(0); p.number = st.ColText(1); p.supplierId = st.ColInt64(2);
        p.supplierName = st.ColText(3); p.orderDate = st.ColText(4); p.expectedDate = st.ColText(5);
        p.status = st.ColText(6); p.totalHT = st.ColDouble(7); p.totalVAT = st.ColDouble(8);
        p.totalTTC = st.ColDouble(9); p.notes = st.ColText(10);
        out.push_back(std::move(p));
    }
    return out;
}

Core::Result<int64_t> BusinessService::CreatePurchaseOrder(Core::PurchaseOrder& po, const std::string& username) {
    if (po.supplierId <= 0) return Core::Result<int64_t>::Failure("Fournisseur obligatoire.");
    if (po.number.empty()) po.number = m_db.NextDocumentNumber("ACH", "PurchaseOrders");
    if (po.orderDate.empty()) po.orderDate = Core::Utils::CurrentDateISO();
    if (!po.lines.empty()) Sales::SalesService::CalculateDocumentTotals(po.lines, po.totalHT, po.totalVAT, po.totalTTC);

    Data::Transaction tx(m_db);
    Data::Statement st(m_db.Raw(),
        "INSERT INTO PurchaseOrders(number, supplier_id, order_date, expected_date, status, total_ht, total_vat, total_ttc, notes) VALUES(?,?,?,?,?,?,?,?,?);");
    st.BindText(1, po.number); st.BindInt64(2, po.supplierId); st.BindText(3, po.orderDate);
    st.BindText(4, po.expectedDate); st.BindText(5, po.status.empty() ? "Commandée" : po.status);
    st.BindDouble(6, po.totalHT); st.BindDouble(7, po.totalVAT); st.BindDouble(8, po.totalTTC);
    st.BindText(9, po.notes);
    if (!st.ExecDone()) return Core::Result<int64_t>::Failure(m_db.LastError());
    po.id = m_db.LastInsertRowId();

    for (auto l : po.lines) {
        Sales::SalesService::CalculateLineTotals(l);
        Data::Statement ls(m_db.Raw(),
            "INSERT INTO Purchases(purchase_order_id, product_id, description, quantity, unit_price, discount_percent, vat_rate, total_ht, total_vat, total_ttc) VALUES(?,?,?,?,?,?,?,?,?,?);");
        ls.BindInt64(1, po.id);
        if (l.productId > 0) ls.BindInt64(2, l.productId); else ls.BindNull(2);
        ls.BindText(3, l.description); ls.BindDouble(4, l.quantity); ls.BindDouble(5, l.unitPrice);
        ls.BindDouble(6, l.discountPercent); ls.BindDouble(7, l.vatRate);
        ls.BindDouble(8, l.totalHT); ls.BindDouble(9, l.totalVAT); ls.BindDouble(10, l.totalTTC);
        ls.ExecDone();
    }
    m_db.LogActivity(username, "Achats", "Commande fournisseur", po.number);
    tx.Commit();
    return Core::Result<int64_t>::Success(po.id);
}

Core::VoidResult BusinessService::ReceivePurchaseOrder(int64_t poId, const std::string& username) {
    Data::Statement st(m_db.Raw(), "SELECT number, status FROM PurchaseOrders WHERE id = ?;");
    st.BindInt64(1, poId);
    if (!st.Step()) return Core::VoidResult::Failure("Commande fournisseur introuvable.");
    std::string num = st.ColText(0);
    if (st.ColText(1) == "Reçue") return Core::VoidResult::Failure("Cette commande est déjà réceptionnée.");

    Data::Statement upd(m_db.Raw(), "UPDATE PurchaseOrders SET status = 'Reçue' WHERE id = ?;");
    upd.BindInt64(1, poId);
    upd.ExecDone();

    // Feed stock automatically
    Data::Statement lst(m_db.Raw(), "SELECT COALESCE(product_id,0), quantity FROM Purchases WHERE purchase_order_id = ?;");
    lst.BindInt64(1, poId);
    while (lst.Step()) {
        int64_t pid = lst.ColInt64(0);
        int qty = static_cast<int>(lst.ColDouble(1));
        if (pid > 0 && qty > 0) {
            m_inventory.RecordMovement(pid, "ENTREE", qty, num, "Réception commande fournisseur", username);
        }
    }
    m_db.LogActivity(username, "Achats", "Réception", num + " réceptionnée et stock alimenté");
    return Core::VoidResult::Success();
}

std::vector<Core::Project> BusinessService::ListProjects() {
    std::vector<Core::Project> out;
    Data::Statement st(m_db.Raw(),
        "SELECT id, code, name, description, manager_name, start_date, end_date, budget, status, progress_percent FROM Projects ORDER BY id DESC;");
    while (st.Step()) {
        out.push_back({st.ColInt64(0), st.ColText(1), st.ColText(2), st.ColText(3), st.ColText(4),
                       st.ColText(5), st.ColText(6), st.ColDouble(7), st.ColText(8), st.ColInt(9)});
    }
    return out;
}

Core::Result<int64_t> BusinessService::CreateProject(const Core::Project& p, const std::string& username) {
    if (p.name.empty()) return Core::Result<int64_t>::Failure("Nom du projet requis.");
    std::string code = p.code;
    if (code.empty()) code = m_db.NextDocumentNumber("PRJ", "Projects");
    Data::Statement st(m_db.Raw(),
        "INSERT INTO Projects(code, name, description, manager_name, start_date, end_date, budget, status, progress_percent) VALUES(?,?,?,?,?,?,?,?,?);");
    st.BindText(1, code); st.BindText(2, p.name); st.BindText(3, p.description);
    st.BindText(4, p.managerName); st.BindText(5, p.startDate.empty() ? Core::Utils::CurrentDateISO() : p.startDate);
    st.BindText(6, p.endDate); st.BindDouble(7, p.budget);
    st.BindText(8, p.status.empty() ? "En cours" : p.status); st.BindInt(9, p.progressPercent);
    if (!st.ExecDone()) return Core::Result<int64_t>::Failure(m_db.LastError());
    m_db.LogActivity(username, "Projets", "Création projet", code + " - " + p.name);
    return Core::Result<int64_t>::Success(m_db.LastInsertRowId());
}

std::vector<Core::ProjectTask> BusinessService::ListTasks(int64_t projectId) {
    std::vector<Core::ProjectTask> out;
    std::string sql =
        "SELECT t.id, t.project_id, p.name, t.title, t.description, t.assignee, t.priority, t.status, t.due_date, t.progress_percent "
        "FROM Tasks t JOIN Projects p ON p.id = t.project_id ";
    if (projectId > 0) sql += "WHERE t.project_id = ? ";
    sql += "ORDER BY t.due_date, t.id;";
    Data::Statement st(m_db.Raw(), sql);
    if (projectId > 0) st.BindInt64(1, projectId);
    while (st.Step()) {
        out.push_back({st.ColInt64(0), st.ColInt64(1), st.ColText(2), st.ColText(3), st.ColText(4),
                       st.ColText(5), st.ColText(6), st.ColText(7), st.ColText(8), st.ColInt(9)});
    }
    return out;
}

Core::Result<int64_t> BusinessService::CreateTask(const Core::ProjectTask& t, const std::string& username) {
    if (t.title.empty() || t.projectId <= 0) return Core::Result<int64_t>::Failure("Projet et titre de tâche requis.");
    Data::Statement st(m_db.Raw(),
        "INSERT INTO Tasks(project_id, title, description, assignee, priority, status, due_date, progress_percent) VALUES(?,?,?,?,?,?,?,?);");
    st.BindInt64(1, t.projectId); st.BindText(2, t.title); st.BindText(3, t.description);
    st.BindText(4, t.assignee); st.BindText(5, t.priority.empty() ? "Normale" : t.priority);
    st.BindText(6, t.status.empty() ? "À faire" : t.status); st.BindText(7, t.dueDate);
    st.BindInt(8, t.progressPercent);
    if (!st.ExecDone()) return Core::Result<int64_t>::Failure(m_db.LastError());
    m_db.LogActivity(username, "Projets", "Création tâche", t.title);
    return Core::Result<int64_t>::Success(m_db.LastInsertRowId());
}

Core::VoidResult BusinessService::UpdateTaskStatus(int64_t taskId, const std::string& status, const std::string& username) {
    int prog = (status == "Terminé") ? 100 : (status == "Revue" ? 80 : (status == "En cours" ? 50 : 0));
    Data::Statement st(m_db.Raw(), "UPDATE Tasks SET status = ?, progress_percent = ? WHERE id = ?;");
    st.BindText(1, status); st.BindInt(2, prog); st.BindInt64(3, taskId);
    if (!st.ExecDone()) return Core::VoidResult::Failure(m_db.LastError());
    m_db.LogActivity(username, "Projets", "Statut tâche", "ID " + std::to_string(taskId) + " -> " + status);
    return Core::VoidResult::Success();
}

std::vector<Core::DocumentRecord> BusinessService::ListDocuments(const std::string& categoryFilter) {
    std::vector<Core::DocumentRecord> out;
    std::string sql =
        "SELECT id, title, category, original_name, stored_path, linked_entity_type, linked_entity_id, size_bytes, uploaded_at, uploaded_by FROM Documents ";
    if (!categoryFilter.empty()) sql += "WHERE category = ? ";
    sql += "ORDER BY id DESC;";
    Data::Statement st(m_db.Raw(), sql);
    if (!categoryFilter.empty()) st.BindText(1, categoryFilter);
    while (st.Step()) {
        out.push_back({st.ColInt64(0), st.ColText(1), st.ColText(2), st.ColText(3), st.ColText(4),
                       st.ColText(5), st.ColInt64(6), st.ColInt64(7), st.ColText(8), st.ColText(9)});
    }
    return out;
}

Core::Result<int64_t> BusinessService::ImportDocument(const std::string& sourceFilePath, const std::string& title,
                                                      const std::string& category, const std::string& linkedType,
                                                      int64_t linkedId, const std::string& username) {
    fs::path src(Core::Utils::Utf8ToWide(sourceFilePath));
    if (!fs::exists(src)) return Core::Result<int64_t>::Failure("Fichier source introuvable.");

    std::string origName = Core::Utils::WideToUtf8(src.filename().wstring());
    std::string safeName = Core::Utils::CurrentDateISO() + "_" + Core::Utils::SanitizeFilename(origName);
    std::string destPath = Core::Utils::GetDocumentsDir() + "\\" + safeName;

    std::error_code ec;
    fs::copy_file(src, fs::path(Core::Utils::Utf8ToWide(destPath)), fs::copy_options::overwrite_existing, ec);
    if (ec) return Core::Result<int64_t>::Failure("Échec de la copie du document.");

    int64_t sizeBytes = static_cast<int64_t>(fs::file_size(fs::path(Core::Utils::Utf8ToWide(destPath)), ec));
    Data::Statement st(m_db.Raw(),
        "INSERT INTO Documents(title, category, original_name, stored_path, linked_entity_type, linked_entity_id, size_bytes, uploaded_at, uploaded_by) "
        "VALUES(?,?,?,?,?,?,?,?,?);");
    st.BindText(1, title.empty() ? origName : title);
    st.BindText(2, category.empty() ? "Autre" : category);
    st.BindText(3, origName); st.BindText(4, destPath);
    st.BindText(5, linkedType); st.BindInt64(6, linkedId);
    st.BindInt64(7, sizeBytes); st.BindText(8, Core::Utils::CurrentDateTimeISO());
    st.BindText(9, username);
    if (!st.ExecDone()) return Core::Result<int64_t>::Failure(m_db.LastError());
    m_db.LogActivity(username, "GED", "Import document", origName);
    return Core::Result<int64_t>::Success(m_db.LastInsertRowId());
}

Core::VoidResult BusinessService::DeleteDocument(int64_t docId, const std::string& username) {
    Data::Statement sel(m_db.Raw(), "SELECT stored_path FROM Documents WHERE id = ?;");
    sel.BindInt64(1, docId);
    std::string path;
    if (sel.Step()) path = sel.ColText(0);
    Data::Statement del(m_db.Raw(), "DELETE FROM Documents WHERE id = ?;");
    del.BindInt64(1, docId);
    if (!del.ExecDone()) return Core::VoidResult::Failure(m_db.LastError());
    if (!path.empty()) {
        std::error_code ec;
        fs::remove(fs::path(Core::Utils::Utf8ToWide(path)), ec);
    }
    m_db.LogActivity(username, "GED", "Suppression document", "ID " + std::to_string(docId));
    return Core::VoidResult::Success();
}

std::vector<Core::GlobalSearchResult> BusinessService::GlobalSearch(const std::string& query) {
    std::vector<Core::GlobalSearchResult> out;
    if (query.empty()) return out;
    std::string pat = "%" + Core::Utils::ToLowerUtf8(query) + "%";

    auto addQuery = [&](const char* sql, const char* cat, Core::ModuleId mod) {
        Data::Statement st(m_db.Raw(), sql);
        st.BindText(1, pat); st.BindText(2, pat);
        while (st.Step()) {
            out.push_back({cat, st.ColInt64(0), st.ColText(1), st.ColText(2), mod});
        }
    };

    addQuery("SELECT id, company_name, code || ' - ' || COALESCE(city,'') FROM Customers WHERE LOWER(company_name) LIKE ? OR LOWER(code) LIKE ? LIMIT 6;", "Client", Core::ModuleId::Customers);
    addQuery("SELECT id, company_name, code || ' - ' || COALESCE(city,'') FROM Suppliers WHERE LOWER(company_name) LIKE ? OR LOWER(code) LIKE ? LIMIT 6;", "Fournisseur", Core::ModuleId::Purchases);
    addQuery("SELECT id, name, sku || ' (Qté: ' || quantity || ')' FROM Products WHERE LOWER(name) LIKE ? OR LOWER(sku) LIKE ? LIMIT 6;", "Produit", Core::ModuleId::Inventory);
    addQuery("SELECT id, number, status || ' - ' || total_ttc || ' €' FROM Quotes WHERE LOWER(number) LIKE ? OR LOWER(status) LIKE ? LIMIT 6;", "Devis", Core::ModuleId::Sales);
    addQuery("SELECT id, number, status || ' - ' || total_ttc || ' €' FROM Orders WHERE LOWER(number) LIKE ? OR LOWER(status) LIKE ? LIMIT 6;", "Commande", Core::ModuleId::Sales);
    addQuery("SELECT id, number, status || ' - ' || total_ttc || ' €' FROM Invoices WHERE LOWER(number) LIKE ? OR LOWER(status) LIKE ? LIMIT 6;", "Facture", Core::ModuleId::Invoicing);
    addQuery("SELECT id, first_name || ' ' || last_name, COALESCE(position,'') FROM Employees WHERE LOWER(first_name || ' ' || last_name) LIKE ? OR LOWER(employee_code) LIKE ? LIMIT 6;", "Salarié", Core::ModuleId::HR);
    addQuery("SELECT id, name, code || ' - ' || status FROM Projects WHERE LOWER(name) LIKE ? OR LOWER(code) LIKE ? LIMIT 6;", "Projet", Core::ModuleId::Projects);
    addQuery("SELECT id, title, category || ' - ' || original_name FROM Documents WHERE LOWER(title) LIKE ? OR LOWER(original_name) LIKE ? LIMIT 6;", "Document", Core::ModuleId::Documents);
    return out;
}

Core::DashboardStats BusinessService::ComputeDashboardStats() {
    Core::DashboardStats st;
    auto scalarD = [&](const char* sql) -> double {
        Data::Statement q(m_db.Raw(), sql);
        return q.Step() ? q.ColDouble(0) : 0.0;
    };
    auto scalarI = [&](const char* sql) -> int {
        Data::Statement q(m_db.Raw(), sql);
        return q.Step() ? q.ColInt(0) : 0;
    };

    std::string ym = Core::Utils::CurrentDateISO().substr(0, 7);
    st.totalRevenue = scalarD("SELECT COALESCE(SUM(total_ht),0) FROM Invoices WHERE doc_type='FACTURE' AND status != 'Annulée';");
    {
        Data::Statement q(m_db.Raw(), "SELECT COALESCE(SUM(total_ht),0) FROM Invoices WHERE doc_type='FACTURE' AND status != 'Annulée' AND issue_date LIKE ?;");
        q.BindText(1, ym + "%");
        st.monthSales = q.Step() ? q.ColDouble(0) : 0.0;
    }
    st.openOrders = scalarI("SELECT COUNT(*) FROM Orders WHERE status IN ('En cours','Préparée');");
    st.pendingInvoices = scalarI("SELECT COUNT(*) FROM Invoices WHERE status IN ('Brouillon','Validée','Partiellement payée');");
    st.overdueInvoices = scalarI("SELECT COUNT(*) FROM Invoices WHERE status = 'En retard';");
    st.customerCount = scalarI("SELECT COUNT(*) FROM Customers;");
    st.supplierCount = scalarI("SELECT COUNT(*) FROM Suppliers;");
    st.stockValue = m_inventory.TotalStockValuation();
    st.stockAlerts = m_inventory.CountLowStockAlerts();

    auto fin = m_accounting.ComputeFinancialSummary();
    st.totalExpenses = fin.totalExpenses;
    st.netProfit = fin.netResult;
    st.cashBalance = fin.cashBalance;

    // Monthly series (last 6 months aggregated from Invoices & AccountingEntries)
    const char* monthNames[] = {"Jan", "Fév", "Mar", "Avr", "Mai", "Jun", "Jul", "Aoû", "Sep", "Oct", "Nov", "Déc"};
    int curYear = std::stoi(ym.substr(0, 4));
    int curMonth = std::stoi(ym.substr(5, 2));
    for (int offset = 5; offset >= 0; --offset) {
        int m = curMonth - offset;
        int y = curYear;
        while (m <= 0) { m += 12; --y; }
        char prefix[16]{}; snprintf(prefix, sizeof(prefix), "%04d-%02d%%", y, m);
        double rev = 0.0, exp = 0.0;
        int cnt = 0;
        {
            Data::Statement q(m_db.Raw(), "SELECT COALESCE(SUM(total_ht),0), COUNT(*) FROM Invoices WHERE doc_type='FACTURE' AND issue_date LIKE ?;");
            q.BindText(1, prefix);
            if (q.Step()) { rev = q.ColDouble(0); cnt = q.ColInt(1); }
        }
        {
            Data::Statement q(m_db.Raw(), "SELECT COALESCE(SUM(debit-credit),0) FROM AccountingEntries WHERE account_code LIKE '6%' AND entry_date LIKE ?;");
            q.BindText(1, prefix);
            if (q.Step()) exp = q.ColDouble(0);
        }
        st.monthlySeries.push_back({monthNames[m - 1], Core::Utils::Round2(rev), Core::Utils::Round2(exp), cnt});
    }

    // Expense breakdown by class 6 account
    {
        Data::Statement q(m_db.Raw(),
            "SELECT COALESCE(a.label, e.account_code), SUM(e.debit - e.credit) "
            "FROM AccountingEntries e LEFT JOIN AccountingAccounts a ON a.code = e.account_code "
            "WHERE e.account_code LIKE '6%' GROUP BY e.account_code ORDER BY 2 DESC LIMIT 5;");
        while (q.Step()) {
            double amt = q.ColDouble(1);
            if (amt > 0) st.expenseBreakdown.push_back({q.ColText(0), Core::Utils::Round2(amt)});
        }
    }

    st.recentActivities = m_db.GetRecentActivities(12);
    return st;
}

} // namespace MyERP::Business
