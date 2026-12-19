#include "MyERP/Sales/SalesService.h"
#include "MyERP/Core/Utils.h"

namespace MyERP::Sales {

SalesService::SalesService(Data::Database& db, Inventory::InventoryService& inventory)
    : m_db(db), m_inventory(inventory) {}

void SalesService::CalculateLineTotals(Core::DocumentLine& line) {
    double gross = line.quantity * line.unitPrice;
    double discount = gross * (line.discountPercent / 100.0);
    line.totalHT = Core::Utils::Round2(gross - discount);
    line.totalVAT = Core::Utils::Round2(line.totalHT * (line.vatRate / 100.0));
    line.totalTTC = Core::Utils::Round2(line.totalHT + line.totalVAT);
}

void SalesService::CalculateDocumentTotals(const std::vector<Core::DocumentLine>& lines,
                                           double& outHT, double& outVAT, double& outTTC) {
    outHT = 0.0; outVAT = 0.0; outTTC = 0.0;
    for (auto l : lines) {
        CalculateLineTotals(l);
        outHT += l.totalHT;
        outVAT += l.totalVAT;
    }
    outHT = Core::Utils::Round2(outHT);
    outVAT = Core::Utils::Round2(outVAT);
    outTTC = Core::Utils::Round2(outHT + outVAT);
}

std::vector<Core::Customer> SalesService::ListCustomers(const std::string& filter) {
    std::vector<Core::Customer> out;
    std::string sql =
        "SELECT id, code, company_name, contact_name, category, email, phone, address, postal_code, city, country, siret, vat_number, notes, created_at "
        "FROM Customers ";
    if (!filter.empty()) {
        sql += "WHERE LOWER(company_name) LIKE ? OR LOWER(code) LIKE ? OR LOWER(COALESCE(contact_name,'')) LIKE ? OR LOWER(COALESCE(city,'')) LIKE ? ";
    }
    sql += "ORDER BY company_name;";
    Data::Statement st(m_db.Raw(), sql);
    if (!filter.empty()) {
        std::string pat = "%" + Core::Utils::ToLowerUtf8(filter) + "%";
        st.BindText(1, pat); st.BindText(2, pat); st.BindText(3, pat); st.BindText(4, pat);
    }
    while (st.Step()) {
        Core::Customer c;
        c.id = st.ColInt64(0); c.code = st.ColText(1); c.companyName = st.ColText(2);
        c.contactName = st.ColText(3); c.category = st.ColText(4); c.email = st.ColText(5);
        c.phone = st.ColText(6); c.address = st.ColText(7); c.postalCode = st.ColText(8);
        c.city = st.ColText(9); c.country = st.ColText(10); c.siret = st.ColText(11);
        c.vatNumber = st.ColText(12); c.notes = st.ColText(13); c.createdAt = st.ColText(14);
        out.push_back(std::move(c));
    }
    return out;
}

Core::Result<Core::Customer> SalesService::GetCustomer(int64_t id) {
    Data::Statement st(m_db.Raw(),
        "SELECT id, code, company_name, contact_name, category, email, phone, address, postal_code, city, country, siret, vat_number, notes, created_at "
        "FROM Customers WHERE id = ?;");
    st.BindInt64(1, id);
    if (!st.Step()) return Core::Result<Core::Customer>::Failure("Client introuvable.");
    Core::Customer c;
    c.id = st.ColInt64(0); c.code = st.ColText(1); c.companyName = st.ColText(2);
    c.contactName = st.ColText(3); c.category = st.ColText(4); c.email = st.ColText(5);
    c.phone = st.ColText(6); c.address = st.ColText(7); c.postalCode = st.ColText(8);
    c.city = st.ColText(9); c.country = st.ColText(10); c.siret = st.ColText(11);
    c.vatNumber = st.ColText(12); c.notes = st.ColText(13); c.createdAt = st.ColText(14);
    return Core::Result<Core::Customer>::Success(std::move(c));
}

Core::Result<int64_t> SalesService::CreateCustomer(const Core::Customer& c, const std::string& username) {
    if (c.companyName.empty()) return Core::Result<int64_t>::Failure("La raison sociale est obligatoire.");
    std::string code = c.code;
    if (code.empty()) {
        Data::Statement cnt(m_db.Raw(), "SELECT COUNT(*) + 1 FROM Customers;");
        int n = cnt.Step() ? cnt.ColInt(0) : 1;
        char buf[32]{};
        snprintf(buf, sizeof(buf), "CLI-%03d", n);
        code = buf;
    }
    Data::Statement st(m_db.Raw(),
        "INSERT INTO Customers(code, company_name, contact_name, category, email, phone, address, postal_code, city, country, siret, vat_number, notes, created_at) "
        "VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?);");
    st.BindText(1, code); st.BindText(2, c.companyName); st.BindText(3, c.contactName);
    st.BindText(4, c.category.empty() ? "Client" : c.category); st.BindText(5, c.email);
    st.BindText(6, c.phone); st.BindText(7, c.address); st.BindText(8, c.postalCode);
    st.BindText(9, c.city); st.BindText(10, c.country.empty() ? "France" : c.country);
    st.BindText(11, c.siret); st.BindText(12, c.vatNumber); st.BindText(13, c.notes);
    st.BindText(14, Core::Utils::CurrentDateISO());
    if (!st.ExecDone()) return Core::Result<int64_t>::Failure(m_db.LastError());
    int64_t id = m_db.LastInsertRowId();
    m_db.LogActivity(username, "CRM", "Création client", code + " - " + c.companyName);
    return Core::Result<int64_t>::Success(id);
}

Core::VoidResult SalesService::UpdateCustomer(const Core::Customer& c, const std::string& username) {
    Data::Statement st(m_db.Raw(),
        "UPDATE Customers SET company_name=?, contact_name=?, category=?, email=?, phone=?, address=?, postal_code=?, city=?, country=?, siret=?, vat_number=?, notes=? WHERE id=?;");
    st.BindText(1, c.companyName); st.BindText(2, c.contactName); st.BindText(3, c.category);
    st.BindText(4, c.email); st.BindText(5, c.phone); st.BindText(6, c.address);
    st.BindText(7, c.postalCode); st.BindText(8, c.city); st.BindText(9, c.country);
    st.BindText(10, c.siret); st.BindText(11, c.vatNumber); st.BindText(12, c.notes);
    st.BindInt64(13, c.id);
    if (!st.ExecDone()) return Core::VoidResult::Failure(m_db.LastError());
    m_db.LogActivity(username, "CRM", "Modification client", c.companyName);
    return Core::VoidResult::Success();
}

Core::VoidResult SalesService::DeleteCustomer(int64_t id, const std::string& username) {
    Data::Statement st(m_db.Raw(), "DELETE FROM Customers WHERE id=?;");
    st.BindInt64(1, id);
    if (!st.ExecDone()) return Core::VoidResult::Failure("Impossible de supprimer un client lié à des factures/commandes.");
    m_db.LogActivity(username, "CRM", "Suppression client", "ID " + std::to_string(id));
    return Core::VoidResult::Success();
}

std::vector<Core::CustomerInteraction> SalesService::ListInteractions(int64_t customerId) {
    std::vector<Core::CustomerInteraction> out;
    Data::Statement st(m_db.Raw(),
        "SELECT id, customer_id, type, subject, summary, interaction_date, author FROM CustomerInteractions WHERE customer_id=? ORDER BY id DESC;");
    st.BindInt64(1, customerId);
    while (st.Step()) {
        out.push_back({st.ColInt64(0), st.ColInt64(1), st.ColText(2), st.ColText(3), st.ColText(4), st.ColText(5), st.ColText(6)});
    }
    return out;
}

Core::Result<int64_t> SalesService::AddInteraction(const Core::CustomerInteraction& i) {
    Data::Statement st(m_db.Raw(),
        "INSERT INTO CustomerInteractions(customer_id, type, subject, summary, interaction_date, author) VALUES(?,?,?,?,?,?);");
    st.BindInt64(1, i.customerId); st.BindText(2, i.type); st.BindText(3, i.subject);
    st.BindText(4, i.summary);
    st.BindText(5, i.date.empty() ? Core::Utils::CurrentDateTimeISO() : i.date);
    st.BindText(6, i.author);
    if (!st.ExecDone()) return Core::Result<int64_t>::Failure(m_db.LastError());
    return Core::Result<int64_t>::Success(m_db.LastInsertRowId());
}

std::vector<Core::Quote> SalesService::ListQuotes(const std::string& statusFilter) {
    std::vector<Core::Quote> out;
    std::string sql =
        "SELECT q.id, q.number, q.customer_id, c.company_name, q.issue_date, q.valid_until, q.status, q.total_ht, q.total_vat, q.total_ttc, q.notes "
        "FROM Quotes q JOIN Customers c ON c.id = q.customer_id ";
    if (!statusFilter.empty()) sql += "WHERE q.status = ? ";
    sql += "ORDER BY q.id DESC;";
    Data::Statement st(m_db.Raw(), sql);
    if (!statusFilter.empty()) st.BindText(1, statusFilter);
    while (st.Step()) {
        Core::Quote q;
        q.id = st.ColInt64(0); q.number = st.ColText(1); q.customerId = st.ColInt64(2);
        q.customerName = st.ColText(3); q.issueDate = st.ColText(4); q.validUntil = st.ColText(5);
        q.status = st.ColText(6); q.totalHT = st.ColDouble(7); q.totalVAT = st.ColDouble(8);
        q.totalTTC = st.ColDouble(9); q.notes = st.ColText(10);
        out.push_back(std::move(q));
    }
    return out;
}

Core::Result<int64_t> SalesService::CreateQuote(Core::Quote& q, const std::string& username) {
    if (q.customerId <= 0) return Core::Result<int64_t>::Failure("Client obligatoire.");
    if (q.number.empty()) q.number = m_db.NextDocumentNumber("DEV", "Quotes");
    if (q.issueDate.empty()) q.issueDate = Core::Utils::CurrentDateISO();
    if (q.validUntil.empty()) q.validUntil = Core::Utils::AddDaysISO(q.issueDate, 30);
    if (!q.lines.empty()) CalculateDocumentTotals(q.lines, q.totalHT, q.totalVAT, q.totalTTC);

    Data::Transaction tx(m_db);
    Data::Statement st(m_db.Raw(),
        "INSERT INTO Quotes(number, customer_id, issue_date, valid_until, status, total_ht, total_vat, total_ttc, notes) VALUES(?,?,?,?,?,?,?,?,?);");
    st.BindText(1, q.number); st.BindInt64(2, q.customerId); st.BindText(3, q.issueDate);
    st.BindText(4, q.validUntil); st.BindText(5, q.status.empty() ? "Brouillon" : q.status);
    st.BindDouble(6, q.totalHT); st.BindDouble(7, q.totalVAT); st.BindDouble(8, q.totalTTC);
    st.BindText(9, q.notes);
    if (!st.ExecDone()) return Core::Result<int64_t>::Failure(m_db.LastError());
    q.id = m_db.LastInsertRowId();

    for (auto l : q.lines) {
        CalculateLineTotals(l);
        Data::Statement ls(m_db.Raw(),
            "INSERT INTO QuoteLines(quote_id, product_id, description, quantity, unit_price, discount_percent, vat_rate, total_ht, total_vat, total_ttc) VALUES(?,?,?,?,?,?,?,?,?,?);");
        ls.BindInt64(1, q.id);
        if (l.productId > 0) ls.BindInt64(2, l.productId); else ls.BindNull(2);
        ls.BindText(3, l.description); ls.BindDouble(4, l.quantity); ls.BindDouble(5, l.unitPrice);
        ls.BindDouble(6, l.discountPercent); ls.BindDouble(7, l.vatRate);
        ls.BindDouble(8, l.totalHT); ls.BindDouble(9, l.totalVAT); ls.BindDouble(10, l.totalTTC);
        ls.ExecDone();
    }
    m_db.LogActivity(username, "Ventes", "Création devis", q.number);
    tx.Commit();
    return Core::Result<int64_t>::Success(q.id);
}

Core::Result<int64_t> SalesService::ConvertQuoteToOrder(int64_t quoteId, const std::string& username) {
    Data::Statement st(m_db.Raw(), "SELECT customer_id, number, total_ht, total_vat, total_ttc, notes FROM Quotes WHERE id = ?;");
    st.BindInt64(1, quoteId);
    if (!st.Step()) return Core::Result<int64_t>::Failure("Devis introuvable.");

    Core::SalesOrder ord;
    ord.customerId = st.ColInt64(0);
    std::string qNum = st.ColText(1);
    ord.quoteId = quoteId;
    ord.orderDate = Core::Utils::CurrentDateISO();
    ord.deliveryDate = Core::Utils::AddDaysISO(ord.orderDate, 10);
    ord.status = "En cours";
    ord.totalHT = st.ColDouble(2);
    ord.totalVAT = st.ColDouble(3);
    ord.totalTTC = st.ColDouble(4);
    ord.notes = "Converti depuis " + qNum + ". " + st.ColText(5);

    Data::Statement lst(m_db.Raw(), "SELECT COALESCE(product_id,0), description, quantity, unit_price, discount_percent, vat_rate FROM QuoteLines WHERE quote_id = ?;");
    lst.BindInt64(1, quoteId);
    while (lst.Step()) {
        Core::DocumentLine l;
        l.productId = lst.ColInt64(0); l.description = lst.ColText(1);
        l.quantity = lst.ColDouble(2); l.unitPrice = lst.ColDouble(3);
        l.discountPercent = lst.ColDouble(4); l.vatRate = lst.ColDouble(5);
        CalculateLineTotals(l);
        ord.lines.push_back(std::move(l));
    }

    auto res = CreateOrder(ord, username);
    if (!res.ok) return res;

    Data::Statement upd(m_db.Raw(), "UPDATE Quotes SET status = 'Converti' WHERE id = ?;");
    upd.BindInt64(1, quoteId);
    upd.ExecDone();
    m_db.LogActivity(username, "Ventes", "Conversion devis -> commande", qNum + " -> " + ord.number);
    return res;
}

std::vector<Core::SalesOrder> SalesService::ListOrders(const std::string& statusFilter) {
    std::vector<Core::SalesOrder> out;
    std::string sql =
        "SELECT o.id, o.number, o.customer_id, c.company_name, COALESCE(o.quote_id,0), o.order_date, o.delivery_date, o.status, o.total_ht, o.total_vat, o.total_ttc, o.notes "
        "FROM Orders o JOIN Customers c ON c.id = o.customer_id ";
    if (!statusFilter.empty()) sql += "WHERE o.status = ? ";
    sql += "ORDER BY o.id DESC;";
    Data::Statement st(m_db.Raw(), sql);
    if (!statusFilter.empty()) st.BindText(1, statusFilter);
    while (st.Step()) {
        Core::SalesOrder o;
        o.id = st.ColInt64(0); o.number = st.ColText(1); o.customerId = st.ColInt64(2);
        o.customerName = st.ColText(3); o.quoteId = st.ColInt64(4); o.orderDate = st.ColText(5);
        o.deliveryDate = st.ColText(6); o.status = st.ColText(7); o.totalHT = st.ColDouble(8);
        o.totalVAT = st.ColDouble(9); o.totalTTC = st.ColDouble(10); o.notes = st.ColText(11);
        out.push_back(std::move(o));
    }
    return out;
}

Core::Result<int64_t> SalesService::CreateOrder(Core::SalesOrder& o, const std::string& username) {
    if (o.customerId <= 0) return Core::Result<int64_t>::Failure("Client obligatoire.");
    if (o.number.empty()) o.number = m_db.NextDocumentNumber("CMD", "Orders");
    if (o.orderDate.empty()) o.orderDate = Core::Utils::CurrentDateISO();
    if (!o.lines.empty()) CalculateDocumentTotals(o.lines, o.totalHT, o.totalVAT, o.totalTTC);

    Data::Transaction tx(m_db);
    Data::Statement st(m_db.Raw(),
        "INSERT INTO Orders(number, customer_id, quote_id, order_date, delivery_date, status, total_ht, total_vat, total_ttc, notes) VALUES(?,?,?,?,?,?,?,?,?,?);");
    st.BindText(1, o.number); st.BindInt64(2, o.customerId);
    if (o.quoteId > 0) st.BindInt64(3, o.quoteId); else st.BindNull(3);
    st.BindText(4, o.orderDate); st.BindText(5, o.deliveryDate);
    st.BindText(6, o.status.empty() ? "En cours" : o.status);
    st.BindDouble(7, o.totalHT); st.BindDouble(8, o.totalVAT); st.BindDouble(9, o.totalTTC);
    st.BindText(10, o.notes);
    if (!st.ExecDone()) return Core::Result<int64_t>::Failure(m_db.LastError());
    o.id = m_db.LastInsertRowId();

    for (auto l : o.lines) {
        CalculateLineTotals(l);
        Data::Statement ls(m_db.Raw(),
            "INSERT INTO OrderLines(order_id, product_id, description, quantity, unit_price, discount_percent, vat_rate, total_ht, total_vat, total_ttc) VALUES(?,?,?,?,?,?,?,?,?,?);");
        ls.BindInt64(1, o.id);
        if (l.productId > 0) ls.BindInt64(2, l.productId); else ls.BindNull(2);
        ls.BindText(3, l.description); ls.BindDouble(4, l.quantity); ls.BindDouble(5, l.unitPrice);
        ls.BindDouble(6, l.discountPercent); ls.BindDouble(7, l.vatRate);
        ls.BindDouble(8, l.totalHT); ls.BindDouble(9, l.totalVAT); ls.BindDouble(10, l.totalTTC);
        ls.ExecDone();
    }
    m_db.LogActivity(username, "Ventes", "Création commande", o.number);
    tx.Commit();
    return Core::Result<int64_t>::Success(o.id);
}

Core::VoidResult SalesService::UpdateOrderStatus(int64_t orderId, const std::string& status, const std::string& username) {
    Data::Statement st(m_db.Raw(), "UPDATE Orders SET status = ? WHERE id = ?;");
    st.BindText(1, status); st.BindInt64(2, orderId);
    if (!st.ExecDone()) return Core::VoidResult::Failure(m_db.LastError());
    m_db.LogActivity(username, "Ventes", "Statut commande", "ID " + std::to_string(orderId) + " -> " + status);
    return Core::VoidResult::Success();
}

Core::Result<int64_t> SalesService::ConvertOrderToInvoice(int64_t orderId, const std::string& username) {
    Data::Statement st(m_db.Raw(), "SELECT customer_id, number, total_ht, total_vat, total_ttc, notes FROM Orders WHERE id = ?;");
    st.BindInt64(1, orderId);
    if (!st.Step()) return Core::Result<int64_t>::Failure("Commande introuvable.");

    Core::Invoice inv;
    inv.customerId = st.ColInt64(0);
    std::string oNum = st.ColText(1);
    inv.orderId = orderId;
    inv.docType = "FACTURE";
    inv.issueDate = Core::Utils::CurrentDateISO();
    inv.dueDate = Core::Utils::AddDaysISO(inv.issueDate, 30);
    inv.status = "Brouillon";
    inv.totalHT = st.ColDouble(2);
    inv.totalVAT = st.ColDouble(3);
    inv.totalTTC = st.ColDouble(4);
    inv.notes = "Facture issue de la commande " + oNum;

    Data::Statement lst(m_db.Raw(), "SELECT COALESCE(product_id,0), description, quantity, unit_price, discount_percent, vat_rate FROM OrderLines WHERE order_id = ?;");
    lst.BindInt64(1, orderId);
    while (lst.Step()) {
        Core::DocumentLine l;
        l.productId = lst.ColInt64(0); l.description = lst.ColText(1);
        l.quantity = lst.ColDouble(2); l.unitPrice = lst.ColDouble(3);
        l.discountPercent = lst.ColDouble(4); l.vatRate = lst.ColDouble(5);
        CalculateLineTotals(l);
        inv.lines.push_back(std::move(l));
    }

    auto res = CreateInvoice(inv, username);
    if (res.ok) UpdateOrderStatus(orderId, "Facturée", username);
    return res;
}

std::vector<Core::Invoice> SalesService::ListInvoices(const std::string& statusFilter) {
    std::vector<Core::Invoice> out;
    std::string sql =
        "SELECT i.id, i.number, i.doc_type, i.customer_id, c.company_name, COALESCE(i.order_id,0), "
        "i.issue_date, i.due_date, i.status, i.payment_terms, i.total_ht, i.total_vat, i.total_ttc, i.amount_paid, i.notes, i.einvoice_status "
        "FROM Invoices i JOIN Customers c ON c.id = i.customer_id ";
    if (!statusFilter.empty()) sql += "WHERE i.status = ? ";
    sql += "ORDER BY i.id DESC;";
    Data::Statement st(m_db.Raw(), sql);
    if (!statusFilter.empty()) st.BindText(1, statusFilter);
    while (st.Step()) {
        Core::Invoice i;
        i.id = st.ColInt64(0); i.number = st.ColText(1); i.docType = st.ColText(2);
        i.customerId = st.ColInt64(3); i.customerName = st.ColText(4); i.orderId = st.ColInt64(5);
        i.issueDate = st.ColText(6); i.dueDate = st.ColText(7); i.status = st.ColText(8);
        i.paymentTerms = st.ColText(9); i.totalHT = st.ColDouble(10); i.totalVAT = st.ColDouble(11);
        i.totalTTC = st.ColDouble(12); i.amountPaid = st.ColDouble(13); i.notes = st.ColText(14);
        i.eInvoiceStatus = st.ColText(15);
        out.push_back(std::move(i));
    }
    return out;
}

Core::Result<Core::Invoice> SalesService::GetInvoice(int64_t id) {
    Data::Statement st(m_db.Raw(),
        "SELECT i.id, i.number, i.doc_type, i.customer_id, c.company_name, COALESCE(i.order_id,0), "
        "i.issue_date, i.due_date, i.status, i.payment_terms, i.total_ht, i.total_vat, i.total_ttc, i.amount_paid, i.notes, i.einvoice_status "
        "FROM Invoices i JOIN Customers c ON c.id = i.customer_id WHERE i.id = ?;");
    st.BindInt64(1, id);
    if (!st.Step()) return Core::Result<Core::Invoice>::Failure("Facture introuvable.");
    Core::Invoice i;
    i.id = st.ColInt64(0); i.number = st.ColText(1); i.docType = st.ColText(2);
    i.customerId = st.ColInt64(3); i.customerName = st.ColText(4); i.orderId = st.ColInt64(5);
    i.issueDate = st.ColText(6); i.dueDate = st.ColText(7); i.status = st.ColText(8);
    i.paymentTerms = st.ColText(9); i.totalHT = st.ColDouble(10); i.totalVAT = st.ColDouble(11);
    i.totalTTC = st.ColDouble(12); i.amountPaid = st.ColDouble(13); i.notes = st.ColText(14);
    i.eInvoiceStatus = st.ColText(15);

    Data::Statement lst(m_db.Raw(),
        "SELECT id, COALESCE(product_id,0), description, quantity, unit_price, discount_percent, vat_rate, total_ht, total_vat, total_ttc "
        "FROM InvoiceLines WHERE invoice_id = ?;");
    lst.BindInt64(1, id);
    while (lst.Step()) {
        Core::DocumentLine l;
        l.id = lst.ColInt64(0); l.productId = lst.ColInt64(1); l.description = lst.ColText(2);
        l.quantity = lst.ColDouble(3); l.unitPrice = lst.ColDouble(4); l.discountPercent = lst.ColDouble(5);
        l.vatRate = lst.ColDouble(6); l.totalHT = lst.ColDouble(7); l.totalVAT = lst.ColDouble(8);
        l.totalTTC = lst.ColDouble(9);
        i.lines.push_back(std::move(l));
    }
    return Core::Result<Core::Invoice>::Success(std::move(i));
}

Core::Result<int64_t> SalesService::CreateInvoice(Core::Invoice& inv, const std::string& username) {
    if (inv.customerId <= 0) return Core::Result<int64_t>::Failure("Client obligatoire.");
    std::string prefix = (inv.docType == "AVOIR") ? "AVR" : "FAC";
    if (inv.number.empty()) inv.number = m_db.NextDocumentNumber(prefix, "Invoices");
    if (inv.issueDate.empty()) inv.issueDate = Core::Utils::CurrentDateISO();
    if (inv.dueDate.empty()) inv.dueDate = Core::Utils::AddDaysISO(inv.issueDate, 30);
    if (!inv.lines.empty()) CalculateDocumentTotals(inv.lines, inv.totalHT, inv.totalVAT, inv.totalTTC);

    Data::Transaction tx(m_db);
    Data::Statement st(m_db.Raw(),
        "INSERT INTO Invoices(number, doc_type, customer_id, order_id, issue_date, due_date, status, payment_terms, total_ht, total_vat, total_ttc, amount_paid, notes, einvoice_status) "
        "VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?);");
    st.BindText(1, inv.number); st.BindText(2, inv.docType.empty() ? "FACTURE" : inv.docType);
    st.BindInt64(3, inv.customerId);
    if (inv.orderId > 0) st.BindInt64(4, inv.orderId); else st.BindNull(4);
    st.BindText(5, inv.issueDate); st.BindText(6, inv.dueDate);
    st.BindText(7, inv.status.empty() ? "Brouillon" : inv.status);
    st.BindText(8, inv.paymentTerms);
    st.BindDouble(9, inv.totalHT); st.BindDouble(10, inv.totalVAT);
    st.BindDouble(11, inv.totalTTC); st.BindDouble(12, inv.amountPaid);
    st.BindText(13, inv.notes); st.BindText(14, inv.eInvoiceStatus);
    if (!st.ExecDone()) return Core::Result<int64_t>::Failure(m_db.LastError());
    inv.id = m_db.LastInsertRowId();

    for (auto l : inv.lines) {
        CalculateLineTotals(l);
        Data::Statement ls(m_db.Raw(),
            "INSERT INTO InvoiceLines(invoice_id, product_id, description, quantity, unit_price, discount_percent, vat_rate, total_ht, total_vat, total_ttc) VALUES(?,?,?,?,?,?,?,?,?,?);");
        ls.BindInt64(1, inv.id);
        if (l.productId > 0) ls.BindInt64(2, l.productId); else ls.BindNull(2);
        ls.BindText(3, l.description); ls.BindDouble(4, l.quantity); ls.BindDouble(5, l.unitPrice);
        ls.BindDouble(6, l.discountPercent); ls.BindDouble(7, l.vatRate);
        ls.BindDouble(8, l.totalHT); ls.BindDouble(9, l.totalVAT); ls.BindDouble(10, l.totalTTC);
        ls.ExecDone();
    }
    m_db.LogActivity(username, "Facturation", "Création " + inv.docType, inv.number + " (" + Core::Utils::FormatMoney(inv.totalTTC) + ")");
    tx.Commit();
    return Core::Result<int64_t>::Success(inv.id);
}

Core::VoidResult SalesService::ValidateInvoice(int64_t invoiceId, const std::string& username) {
    auto res = GetInvoice(invoiceId);
    if (!res.ok) return Core::VoidResult::Failure(res.error);
    auto& inv = res.value;
    if (inv.status != "Brouillon") return Core::VoidResult::Failure("Seule une facture brouillon peut être validée.");

    Data::Statement st(m_db.Raw(), "UPDATE Invoices SET status = 'Validée' WHERE id = ?;");
    st.BindInt64(1, invoiceId);
    if (!st.ExecDone()) return Core::VoidResult::Failure(m_db.LastError());

    // Decrement stock for linked products on standard invoice
    if (inv.docType == "FACTURE") {
        for (const auto& l : inv.lines) {
            if (l.productId > 0) {
                m_inventory.RecordMovement(l.productId, "SORTIE", -static_cast<int>(l.quantity),
                                           inv.number, "Validation facture client", username);
            }
        }
    }

    // Generate balanced double-entry accounting entries (Journal VE)
    if (inv.totalTTC > 0.0 && inv.docType == "FACTURE") {
        std::string dt = inv.issueDate;
        Data::Statement e1(m_db.Raw(), "INSERT INTO AccountingEntries(entry_date,journal_code,account_code,reference,label,debit,credit) VALUES(?,'VE','411000',?,?,?,0);");
        e1.BindText(1, dt); e1.BindText(2, inv.number); e1.BindText(3, "Client " + inv.customerName); e1.BindDouble(4, inv.totalTTC); e1.ExecDone();

        Data::Statement e2(m_db.Raw(), "INSERT INTO AccountingEntries(entry_date,journal_code,account_code,reference,label,debit,credit) VALUES(?,'VE','706000',?,?,0,?);");
        e2.BindText(1, dt); e2.BindText(2, inv.number); e2.BindText(3, "Vente HT " + inv.number); e2.BindDouble(4, inv.totalHT); e2.ExecDone();

        if (inv.totalVAT > 0.0) {
            Data::Statement e3(m_db.Raw(), "INSERT INTO AccountingEntries(entry_date,journal_code,account_code,reference,label,debit,credit) VALUES(?,'VE','445710',?,?,0,?);");
            e3.BindText(1, dt); e3.BindText(2, inv.number); e3.BindText(3, "TVA collectée " + inv.number); e3.BindDouble(4, inv.totalVAT); e3.ExecDone();
        }
    }

    m_db.LogActivity(username, "Facturation", "Validation facture", inv.number);
    return Core::VoidResult::Success();
}

Core::Result<int64_t> SalesService::CreateCreditNote(int64_t sourceInvoiceId, const std::string& reason, const std::string& username) {
    auto res = GetInvoice(sourceInvoiceId);
    if (!res.ok) return Core::Result<int64_t>::Failure(res.error);
    Core::Invoice av = res.value;
    av.id = 0;
    av.number.clear();
    av.docType = "AVOIR";
    av.issueDate = Core::Utils::CurrentDateISO();
    av.dueDate = av.issueDate;
    av.status = "Validée";
    av.amountPaid = 0.0;
    av.totalHT = -av.totalHT;
    av.totalVAT = -av.totalVAT;
    av.totalTTC = -av.totalTTC;
    av.notes = "Avoir sur " + res.value.number + " : " + reason;
    for (auto& l : av.lines) l.unitPrice = -l.unitPrice;
    return CreateInvoice(av, username);
}

std::vector<Core::Payment> SalesService::ListPayments(int64_t invoiceId) {
    std::vector<Core::Payment> out;
    std::string sql =
        "SELECT p.id, p.invoice_id, i.number, p.payment_date, p.amount, p.method, p.reference, p.notes "
        "FROM Payments p JOIN Invoices i ON i.id = p.invoice_id ";
    if (invoiceId > 0) sql += "WHERE p.invoice_id = ? ";
    sql += "ORDER BY p.id DESC;";
    Data::Statement st(m_db.Raw(), sql);
    if (invoiceId > 0) st.BindInt64(1, invoiceId);
    while (st.Step()) {
        out.push_back({st.ColInt64(0), st.ColInt64(1), st.ColText(2), st.ColText(3),
                       st.ColDouble(4), st.ColText(5), st.ColText(6), st.ColText(7)});
    }
    return out;
}

Core::Result<int64_t> SalesService::RecordPayment(const Core::Payment& p, const std::string& username) {
    if (p.amount <= 0.0) return Core::Result<int64_t>::Failure("Le montant du règlement doit être positif.");
    auto invRes = GetInvoice(p.invoiceId);
    if (!invRes.ok) return Core::Result<int64_t>::Failure(invRes.error);
    auto& inv = invRes.value;

    std::string dt = p.paymentDate.empty() ? Core::Utils::CurrentDateISO() : p.paymentDate;
    Data::Transaction tx(m_db);
    Data::Statement ins(m_db.Raw(), "INSERT INTO Payments(invoice_id, payment_date, amount, method, reference, notes) VALUES(?,?,?,?,?,?);");
    ins.BindInt64(1, p.invoiceId); ins.BindText(2, dt); ins.BindDouble(3, p.amount);
    ins.BindText(4, p.method); ins.BindText(5, p.reference); ins.BindText(6, p.notes);
    if (!ins.ExecDone()) return Core::Result<int64_t>::Failure(m_db.LastError());
    int64_t payId = m_db.LastInsertRowId();

    double newPaid = Core::Utils::Round2(inv.amountPaid + p.amount);
    std::string newStatus = (newPaid + 0.01 >= inv.totalTTC) ? "Payée" : "Partiellement payée";
    Data::Statement upd(m_db.Raw(), "UPDATE Invoices SET amount_paid = ?, status = ? WHERE id = ?;");
    upd.BindDouble(1, newPaid); upd.BindText(2, newStatus); upd.BindInt64(3, inv.id);
    upd.ExecDone();

    // Auto banking entry (Journal BQ)
    Data::Statement e1(m_db.Raw(), "INSERT INTO AccountingEntries(entry_date,journal_code,account_code,reference,label,debit,credit,reconciled) VALUES(?,'BQ','512000',?,?,?,0,1);");
    e1.BindText(1, dt); e1.BindText(2, p.reference.empty() ? inv.number : p.reference); e1.BindText(3, "Règlement " + inv.number); e1.BindDouble(4, p.amount); e1.ExecDone();
    Data::Statement e2(m_db.Raw(), "INSERT INTO AccountingEntries(entry_date,journal_code,account_code,reference,label,debit,credit,reconciled) VALUES(?,'BQ','411000',?,?,0,?,1);");
    e2.BindText(1, dt); e2.BindText(2, p.reference.empty() ? inv.number : p.reference); e2.BindText(3, "Solde client " + inv.customerName); e2.BindDouble(4, p.amount); e2.ExecDone();

    m_db.LogActivity(username, "Facturation", "Règlement reçu", inv.number + " : " + Core::Utils::FormatMoney(p.amount));
    tx.Commit();
    return Core::Result<int64_t>::Success(payId);
}

} // namespace MyERP::Sales
