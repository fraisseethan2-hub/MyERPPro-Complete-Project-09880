#include "MyERP/Data/Database.h"
#include "MyERP/Core/Utils.h"
#include "MyERP/Security/SecurityManager.h"
#include <sqlite3.h>
#include <sstream>
#include <iomanip>
#include <filesystem>

namespace MyERP::Data {

Statement::Statement(sqlite3* db, const std::string& sql) {
    if (!db) return;
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &m_stmt, nullptr) != SQLITE_OK) {
        Core::Utils::LogError(std::string("SQLite prepare error: ") + sqlite3_errmsg(db) + " | SQL: " + sql);
        m_stmt = nullptr;
    }
}

Statement::~Statement() {
    if (m_stmt) sqlite3_finalize(m_stmt);
}

void Statement::BindInt64(int idx, int64_t val) { if (m_stmt) sqlite3_bind_int64(m_stmt, idx, val); }
void Statement::BindInt(int idx, int val) { if (m_stmt) sqlite3_bind_int(m_stmt, idx, val); }
void Statement::BindDouble(int idx, double val) { if (m_stmt) sqlite3_bind_double(m_stmt, idx, val); }
void Statement::BindText(int idx, const std::string& val) {
    if (m_stmt) sqlite3_bind_text(m_stmt, idx, val.c_str(), static_cast<int>(val.size()), SQLITE_TRANSIENT);
}
void Statement::BindNull(int idx) { if (m_stmt) sqlite3_bind_null(m_stmt, idx); }

bool Statement::Step() {
    if (!m_stmt) return false;
    return sqlite3_step(m_stmt) == SQLITE_ROW;
}

bool Statement::ExecDone() {
    if (!m_stmt) return false;
    int rc = sqlite3_step(m_stmt);
    return rc == SQLITE_DONE || rc == SQLITE_ROW;
}

void Statement::Reset() {
    if (m_stmt) {
        sqlite3_reset(m_stmt);
        sqlite3_clear_bindings(m_stmt);
    }
}

int64_t Statement::ColInt64(int col) const { return m_stmt ? sqlite3_column_int64(m_stmt, col) : 0; }
int Statement::ColInt(int col) const { return m_stmt ? sqlite3_column_int(m_stmt, col) : 0; }
double Statement::ColDouble(int col) const { return m_stmt ? sqlite3_column_double(m_stmt, col) : 0.0; }
std::string Statement::ColText(int col) const {
    if (!m_stmt) return {};
    const unsigned char* txt = sqlite3_column_text(m_stmt, col);
    return txt ? reinterpret_cast<const char*>(txt) : std::string{};
}

Transaction::Transaction(Database& db) : m_db(db) {
    if (m_db.Execute("BEGIN IMMEDIATE TRANSACTION;").ok) m_active = true;
}

Transaction::~Transaction() {
    if (m_active) Rollback();
}

void Transaction::Commit() {
    if (m_active) {
        m_db.Execute("COMMIT;");
        m_active = false;
    }
}

void Transaction::Rollback() {
    if (m_active) {
        m_db.Execute("ROLLBACK;");
        m_active = false;
    }
}

Database::Database() = default;
Database::~Database() { Close(); }

Core::VoidResult Database::Open(const std::string& dbPath) {
    Close();
    auto parent = std::filesystem::path(Core::Utils::Utf8ToWide(dbPath)).parent_path();
    if (!parent.empty()) {
        std::error_code ec;
        std::filesystem::create_directories(parent, ec);
    }
    int rc = sqlite3_open_v2(dbPath.c_str(), &m_db,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX, nullptr);
    if (rc != SQLITE_OK) {
        std::string err = m_db ? sqlite3_errmsg(m_db) : "Erreur ouverture SQLite";
        Close();
        return Core::VoidResult::Failure(err);
    }
    m_path = dbPath;
    Execute("PRAGMA foreign_keys = ON;");
    Execute("PRAGMA journal_mode = WAL;");
    Execute("PRAGMA synchronous = NORMAL;");
    return Core::VoidResult::Success();
}

void Database::Close() {
    if (m_db) {
        sqlite3_close(m_db);
        m_db = nullptr;
    }
}

Core::VoidResult Database::Execute(const std::string& sql) {
    if (!m_db) return Core::VoidResult::Failure("Base de données fermée");
    char* errmsg = nullptr;
    int rc = sqlite3_exec(m_db, sql.c_str(), nullptr, nullptr, &errmsg);
    if (rc != SQLITE_OK) {
        std::string err = errmsg ? errmsg : sqlite3_errmsg(m_db);
        if (errmsg) sqlite3_free(errmsg);
        Core::Utils::LogError("SQLite exec error: " + err);
        return Core::VoidResult::Failure(err);
    }
    return Core::VoidResult::Success();
}

int64_t Database::LastInsertRowId() const {
    return m_db ? sqlite3_last_insert_rowid(m_db) : 0;
}

std::string Database::LastError() const {
    return m_db ? sqlite3_errmsg(m_db) : "Aucune connexion";
}

Core::VoidResult Database::InitializeSchema() {
    const char* ddl = R"SQL(
CREATE TABLE IF NOT EXISTS Roles (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    code TEXT UNIQUE NOT NULL,
    name TEXT NOT NULL,
    description TEXT
);

CREATE TABLE IF NOT EXISTS Permissions (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    role_id INTEGER NOT NULL REFERENCES Roles(id) ON DELETE CASCADE,
    module_code TEXT NOT NULL,
    permission_mask INTEGER NOT NULL DEFAULT 0,
    UNIQUE(role_id, module_code)
);

CREATE TABLE IF NOT EXISTS Users (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    username TEXT UNIQUE NOT NULL,
    full_name TEXT NOT NULL,
    email TEXT,
    password_hash TEXT NOT NULL,
    role_id INTEGER NOT NULL REFERENCES Roles(id),
    active INTEGER NOT NULL DEFAULT 1,
    last_login TEXT,
    created_at TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS Customers (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    code TEXT UNIQUE NOT NULL,
    company_name TEXT NOT NULL,
    contact_name TEXT,
    category TEXT NOT NULL DEFAULT 'Client',
    email TEXT,
    phone TEXT,
    address TEXT,
    postal_code TEXT,
    city TEXT,
    country TEXT NOT NULL DEFAULT 'France',
    siret TEXT,
    vat_number TEXT,
    notes TEXT,
    created_at TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS CustomerInteractions (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    customer_id INTEGER NOT NULL REFERENCES Customers(id) ON DELETE CASCADE,
    type TEXT NOT NULL,
    subject TEXT NOT NULL,
    summary TEXT,
    interaction_date TEXT NOT NULL,
    author TEXT
);

CREATE TABLE IF NOT EXISTS Suppliers (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    code TEXT UNIQUE NOT NULL,
    company_name TEXT NOT NULL,
    contact_name TEXT,
    email TEXT,
    phone TEXT,
    address TEXT,
    postal_code TEXT,
    city TEXT,
    country TEXT NOT NULL DEFAULT 'France',
    siret TEXT,
    payment_terms TEXT DEFAULT '30 jours fin de mois',
    notes TEXT,
    created_at TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS Categories (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT UNIQUE NOT NULL,
    description TEXT
);

CREATE TABLE IF NOT EXISTS Products (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    sku TEXT UNIQUE NOT NULL,
    name TEXT NOT NULL,
    description TEXT,
    category_id INTEGER REFERENCES Categories(id) ON DELETE SET NULL,
    purchase_price REAL NOT NULL DEFAULT 0,
    sale_price REAL NOT NULL DEFAULT 0,
    vat_rate REAL NOT NULL DEFAULT 20,
    quantity INTEGER NOT NULL DEFAULT 0,
    min_stock INTEGER NOT NULL DEFAULT 5,
    max_stock INTEGER NOT NULL DEFAULT 500,
    alert_threshold INTEGER NOT NULL DEFAULT 10,
    unit TEXT NOT NULL DEFAULT 'Unité',
    active INTEGER NOT NULL DEFAULT 1
);

CREATE TABLE IF NOT EXISTS StockMovements (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    product_id INTEGER NOT NULL REFERENCES Products(id) ON DELETE CASCADE,
    type TEXT NOT NULL,
    quantity_delta INTEGER NOT NULL,
    quantity_after INTEGER NOT NULL,
    reference TEXT,
    reason TEXT,
    created_at TEXT NOT NULL,
    created_by TEXT
);

CREATE TABLE IF NOT EXISTS Quotes (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    number TEXT UNIQUE NOT NULL,
    customer_id INTEGER NOT NULL REFERENCES Customers(id),
    issue_date TEXT NOT NULL,
    valid_until TEXT NOT NULL,
    status TEXT NOT NULL DEFAULT 'Brouillon',
    total_ht REAL NOT NULL DEFAULT 0,
    total_vat REAL NOT NULL DEFAULT 0,
    total_ttc REAL NOT NULL DEFAULT 0,
    notes TEXT
);

CREATE TABLE IF NOT EXISTS QuoteLines (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    quote_id INTEGER NOT NULL REFERENCES Quotes(id) ON DELETE CASCADE,
    product_id INTEGER REFERENCES Products(id) ON DELETE SET NULL,
    description TEXT NOT NULL,
    quantity REAL NOT NULL,
    unit_price REAL NOT NULL,
    discount_percent REAL NOT NULL DEFAULT 0,
    vat_rate REAL NOT NULL DEFAULT 20,
    total_ht REAL NOT NULL,
    total_vat REAL NOT NULL,
    total_ttc REAL NOT NULL
);

CREATE TABLE IF NOT EXISTS Orders (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    number TEXT UNIQUE NOT NULL,
    customer_id INTEGER NOT NULL REFERENCES Customers(id),
    quote_id INTEGER REFERENCES Quotes(id) ON DELETE SET NULL,
    order_date TEXT NOT NULL,
    delivery_date TEXT,
    status TEXT NOT NULL DEFAULT 'En cours',
    total_ht REAL NOT NULL DEFAULT 0,
    total_vat REAL NOT NULL DEFAULT 0,
    total_ttc REAL NOT NULL DEFAULT 0,
    notes TEXT
);

CREATE TABLE IF NOT EXISTS OrderLines (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    order_id INTEGER NOT NULL REFERENCES Orders(id) ON DELETE CASCADE,
    product_id INTEGER REFERENCES Products(id) ON DELETE SET NULL,
    description TEXT NOT NULL,
    quantity REAL NOT NULL,
    unit_price REAL NOT NULL,
    discount_percent REAL NOT NULL DEFAULT 0,
    vat_rate REAL NOT NULL DEFAULT 20,
    total_ht REAL NOT NULL,
    total_vat REAL NOT NULL,
    total_ttc REAL NOT NULL
);

CREATE TABLE IF NOT EXISTS Invoices (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    number TEXT UNIQUE NOT NULL,
    doc_type TEXT NOT NULL DEFAULT 'FACTURE',
    customer_id INTEGER NOT NULL REFERENCES Customers(id),
    order_id INTEGER REFERENCES Orders(id) ON DELETE SET NULL,
    issue_date TEXT NOT NULL,
    due_date TEXT NOT NULL,
    status TEXT NOT NULL DEFAULT 'Brouillon',
    payment_terms TEXT DEFAULT '30 jours',
    total_ht REAL NOT NULL DEFAULT 0,
    total_vat REAL NOT NULL DEFAULT 0,
    total_ttc REAL NOT NULL DEFAULT 0,
    amount_paid REAL NOT NULL DEFAULT 0,
    notes TEXT,
    einvoice_status TEXT DEFAULT 'Non transmis (Factur-X ready)'
);

CREATE TABLE IF NOT EXISTS InvoiceLines (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    invoice_id INTEGER NOT NULL REFERENCES Invoices(id) ON DELETE CASCADE,
    product_id INTEGER REFERENCES Products(id) ON DELETE SET NULL,
    description TEXT NOT NULL,
    quantity REAL NOT NULL,
    unit_price REAL NOT NULL,
    discount_percent REAL NOT NULL DEFAULT 0,
    vat_rate REAL NOT NULL DEFAULT 20,
    total_ht REAL NOT NULL,
    total_vat REAL NOT NULL,
    total_ttc REAL NOT NULL
);

CREATE TABLE IF NOT EXISTS Payments (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    invoice_id INTEGER NOT NULL REFERENCES Invoices(id) ON DELETE CASCADE,
    payment_date TEXT NOT NULL,
    amount REAL NOT NULL,
    method TEXT NOT NULL,
    reference TEXT,
    notes TEXT
);

CREATE TABLE IF NOT EXISTS PurchaseOrders (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    number TEXT UNIQUE NOT NULL,
    supplier_id INTEGER NOT NULL REFERENCES Suppliers(id),
    order_date TEXT NOT NULL,
    expected_date TEXT,
    status TEXT NOT NULL DEFAULT 'Commandée',
    total_ht REAL NOT NULL DEFAULT 0,
    total_vat REAL NOT NULL DEFAULT 0,
    total_ttc REAL NOT NULL DEFAULT 0,
    notes TEXT
);

CREATE TABLE IF NOT EXISTS Purchases (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    purchase_order_id INTEGER NOT NULL REFERENCES PurchaseOrders(id) ON DELETE CASCADE,
    product_id INTEGER REFERENCES Products(id) ON DELETE SET NULL,
    description TEXT NOT NULL,
    quantity REAL NOT NULL,
    unit_price REAL NOT NULL,
    discount_percent REAL NOT NULL DEFAULT 0,
    vat_rate REAL NOT NULL DEFAULT 20,
    total_ht REAL NOT NULL,
    total_vat REAL NOT NULL,
    total_ttc REAL NOT NULL
);

CREATE TABLE IF NOT EXISTS AccountingAccounts (
    code TEXT PRIMARY KEY,
    label TEXT NOT NULL,
    account_class TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS AccountingEntries (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    entry_date TEXT NOT NULL,
    journal_code TEXT NOT NULL,
    account_code TEXT NOT NULL,
    reference TEXT,
    label TEXT NOT NULL,
    debit REAL NOT NULL DEFAULT 0,
    credit REAL NOT NULL DEFAULT 0,
    reconciled INTEGER NOT NULL DEFAULT 0,
    validated INTEGER NOT NULL DEFAULT 1
);

CREATE TABLE IF NOT EXISTS Employees (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    employee_code TEXT UNIQUE NOT NULL,
    first_name TEXT NOT NULL,
    last_name TEXT NOT NULL,
    email TEXT,
    phone TEXT,
    department TEXT,
    position TEXT,
    contract_type TEXT,
    hire_date TEXT,
    status TEXT NOT NULL DEFAULT 'Actif',
    indicative_salary REAL NOT NULL DEFAULT 0,
    notes TEXT
);

CREATE TABLE IF NOT EXISTS LeaveRequests (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    employee_id INTEGER NOT NULL REFERENCES Employees(id) ON DELETE CASCADE,
    leave_type TEXT NOT NULL,
    start_date TEXT NOT NULL,
    end_date TEXT NOT NULL,
    status TEXT NOT NULL DEFAULT 'En attente',
    comment TEXT
);

CREATE TABLE IF NOT EXISTS Projects (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    code TEXT UNIQUE NOT NULL,
    name TEXT NOT NULL,
    description TEXT,
    manager_name TEXT,
    start_date TEXT,
    end_date TEXT,
    budget REAL NOT NULL DEFAULT 0,
    status TEXT NOT NULL DEFAULT 'En cours',
    progress_percent INTEGER NOT NULL DEFAULT 0
);

CREATE TABLE IF NOT EXISTS Tasks (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    project_id INTEGER NOT NULL REFERENCES Projects(id) ON DELETE CASCADE,
    title TEXT NOT NULL,
    description TEXT,
    assignee TEXT,
    priority TEXT NOT NULL DEFAULT 'Normale',
    status TEXT NOT NULL DEFAULT 'À faire',
    due_date TEXT,
    progress_percent INTEGER NOT NULL DEFAULT 0
);

CREATE TABLE IF NOT EXISTS Documents (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    title TEXT NOT NULL,
    category TEXT NOT NULL,
    original_name TEXT NOT NULL,
    stored_path TEXT NOT NULL,
    linked_entity_type TEXT,
    linked_entity_id INTEGER DEFAULT 0,
    size_bytes INTEGER NOT NULL DEFAULT 0,
    uploaded_at TEXT NOT NULL,
    uploaded_by TEXT
);

CREATE TABLE IF NOT EXISTS Notifications (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    level TEXT NOT NULL DEFAULT 'INFO',
    title TEXT NOT NULL,
    message TEXT NOT NULL,
    is_read INTEGER NOT NULL DEFAULT 0,
    created_at TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS ActivityLogs (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    timestamp TEXT NOT NULL,
    username TEXT NOT NULL,
    module TEXT NOT NULL,
    action TEXT NOT NULL,
    details TEXT
);

CREATE TABLE IF NOT EXISTS ApplicationSettings (
    setting_key TEXT PRIMARY KEY,
    setting_value TEXT NOT NULL
);

CREATE INDEX IF NOT EXISTS idx_customers_name ON Customers(company_name);
CREATE INDEX IF NOT EXISTS idx_suppliers_name ON Suppliers(company_name);
CREATE INDEX IF NOT EXISTS idx_products_sku ON Products(sku);
CREATE INDEX IF NOT EXISTS idx_invoices_customer ON Invoices(customer_id);
CREATE INDEX IF NOT EXISTS idx_invoices_status ON Invoices(status);
CREATE INDEX IF NOT EXISTS idx_entries_date ON AccountingEntries(entry_date);
CREATE INDEX IF NOT EXISTS idx_tasks_project ON Tasks(project_id);
CREATE INDEX IF NOT EXISTS idx_logs_ts ON ActivityLogs(timestamp);
)SQL";

    auto res = Execute(ddl);
    if (!res.ok) return res;

    // Seed roles if absent
    const std::vector<std::tuple<std::string, std::string, std::string>> roles = {
        {"ADMIN", "Administrateur", "Accès complet à tous les modules et à la sécurité"},
        {"DIRECTION", "Direction", "Pilotage global, validation et lecture transverse"},
        {"ACCOUNTING", "Comptabilité", "Facturation, comptabilité, règlements et rapports"},
        {"SALES", "Commercial", "Clients, devis, commandes, facturation et suivi"},
        {"INVENTORY", "Gestionnaire de stock", "Articles, mouvements, inventaires et achats"},
        {"HR", "Ressources humaines", "Salariés, contrats, congés et documents RH"},
        {"VIEWER", "Consultation", "Accès en lecture seule (hors données RH/sécurité)"}
    };
    for (const auto& [code, name, desc] : roles) {
        Statement st(m_db, "INSERT OR IGNORE INTO Roles(code, name, description) VALUES(?, ?, ?);");
        st.BindText(1, code);
        st.BindText(2, name);
        st.BindText(3, desc);
        st.ExecDone();
    }

    // Seed default PCG-inspired French chart of accounts
    const std::vector<std::tuple<std::string, std::string, std::string>> accounts = {
        {"401000", "Fournisseurs", "Passif"},
        {"411000", "Clients", "Actif"},
        {"445660", "TVA déductible sur autres biens et services", "Actif"},
        {"445710", "TVA collectée", "Passif"},
        {"512000", "Banque", "Trésorerie"},
        {"530000", "Caisse", "Trésorerie"},
        {"601000", "Achats de matières et marchandises", "Charges"},
        {"606000", "Achats non stockés / fournitures", "Charges"},
        {"613000", "Locations et charges locatives", "Charges"},
        {"622000", "Honoraires et sous-traitance", "Charges"},
        {"641000", "Rémunérations du personnel", "Charges"},
        {"701000", "Ventes de produits finis", "Produits"},
        {"706000", "Prestations de services", "Produits"},
        {"707000", "Ventes de marchandises", "Produits"}
    };
    for (const auto& [code, label, cls] : accounts) {
        Statement st(m_db, "INSERT OR IGNORE INTO AccountingAccounts(code, label, account_class) VALUES(?, ?, ?);");
        st.BindText(1, code);
        st.BindText(2, label);
        st.BindText(3, cls);
        st.ExecDone();
    }

    // Ensure default Admin exists (admin / Admin@2026!)
    {
        Statement chk(m_db, "SELECT COUNT(*) FROM Users;");
        if (chk.Step() && chk.ColInt(0) == 0) {
            Core::User admin;
            admin.username = "admin";
            admin.fullName = "Administrateur Principal";
            admin.email = "admin@myerppro.fr";
            admin.roleCode = "ADMIN";
            admin.active = true;
            CreateUser(admin, "Admin@2026!");
            PushNotification("INFO", "Bienvenue dans My ERP Pro", "Compte administrateur créé. Pensez à modifier le mot de passe par défaut dans Utilisateurs & Droits.");
        }
    }

    return Core::VoidResult::Success();
}

Core::VoidResult Database::SeedDemoDataIfEmpty() {
    Statement chk(m_db, "SELECT COUNT(*) FROM Customers;");
    if (chk.Step() && chk.ColInt(0) > 0) return Core::VoidResult::Success();

    Transaction tx(*this);
    std::string today = Core::Utils::CurrentDateISO();

    // Categories
    const char* cats[] = {"Informatique", "Services & Conseil", "Mobilier", "Licences Logicielles"};
    for (const char* c : cats) {
        Statement st(m_db, "INSERT OR IGNORE INTO Categories(name, description) VALUES(?, ?);");
        st.BindText(1, c);
        st.BindText(2, std::string("Catégorie ") + c);
        st.ExecDone();
    }

    // Customers
    struct CustSeed { const char *code, *comp, *contact, *cat, *email, *phone, *city, *siret; };
    const CustSeed custs[] = {
        {"CLI-001", "Atelier Lumière SAS", "Claire Moreau", "VIP", "c.moreau@atelier-lumiere.fr", "01 42 55 18 90", "Paris", "81234567800014"},
        {"CLI-002", "Hexagone Industrie", "Marc Laurent", "Client", "m.laurent@hexagone-ind.fr", "04 72 19 33 40", "Lyon", "52345678900021"},
        {"CLI-003", "Nordic Logistics FR", "Sophie Bernard", "Client", "s.bernard@nordic-log.fr", "03 20 88 12 05", "Lille", "63456789000038"},
        {"CLI-004", "Azur Digital Studio", "Julien Petit", "Prospect", "j.petit@azur-digital.fr", "04 93 41 67 22", "Nice", "74567890100045"}
    };
    for (const auto& c : custs) {
        Statement st(m_db, "INSERT INTO Customers(code, company_name, contact_name, category, email, phone, address, postal_code, city, country, siret, created_at) VALUES(?,?,?,?,?,?,'10 Avenue Centrale','75001',?,'France',?,?);");
        st.BindText(1, c.code); st.BindText(2, c.comp); st.BindText(3, c.contact);
        st.BindText(4, c.cat); st.BindText(5, c.email); st.BindText(6, c.phone);
        st.BindText(7, c.city); st.BindText(8, c.siret); st.BindText(9, today);
        st.ExecDone();
    }

    // Suppliers
    struct SupSeed { const char *code, *comp, *contact, *email, *phone, *city; };
    const SupSeed sups[] = {
        {"FRN-001", "TechDistrib Europe", "Antoine Lefèvre", "commandes@techdistrib.eu", "01 55 80 40 10", "Nanterre"},
        {"FRN-002", "BuroDesign France", "Élodie Roux", "pro@burodesign.fr", "02 40 73 21 90", "Nantes"}
    };
    for (const auto& s : sups) {
        Statement st(m_db, "INSERT INTO Suppliers(code, company_name, contact_name, email, phone, city, country, created_at) VALUES(?,?,?,?,?,?,'France',?);");
        st.BindText(1, s.code); st.BindText(2, s.comp); st.BindText(3, s.contact);
        st.BindText(4, s.email); st.BindText(5, s.phone); st.BindText(6, s.city);
        st.BindText(7, today);
        st.ExecDone();
    }

    // Products
    struct ProdSeed { const char *sku, *name; int catId; double pp, sp; int qty, alert; };
    const ProdSeed prods[] = {
        {"ART-1001", "Station de travail Pro x64", 1, 890.0, 1490.0, 14, 5},
        {"ART-1002", "Écran 27\" 4K IPS", 1, 240.0, 429.0, 6, 8}, // alerte stock
        {"ART-2001", "Audit & Intégration ERP (Jour)", 2, 320.0, 850.0, 99, 5},
        {"ART-3001", "Bureau ergonomique motorisé", 3, 290.0, 580.0, 3, 5}, // alerte stock
        {"ART-4001", "Licence annuelle Suite Pro", 4, 120.0, 390.0, 45, 10}
    };
    for (const auto& p : prods) {
        Statement st(m_db, "INSERT INTO Products(sku, name, description, category_id, purchase_price, sale_price, vat_rate, quantity, min_stock, max_stock, alert_threshold, unit) VALUES(?,?,?,?,?,?,20.0,?,3,200,?,'Unité');");
        st.BindText(1, p.sku); st.BindText(2, p.name); st.BindText(3, p.name);
        st.BindInt(4, p.catId); st.BindDouble(5, p.pp); st.BindDouble(6, p.sp);
        st.BindInt(7, p.qty); st.BindInt(8, p.alert);
        st.ExecDone();
    }

    // Employees
    struct EmpSeed { const char *code, *fn, *ln, *dept, *pos, *ctype; double sal; };
    const EmpSeed emps[] = {
        {"EMP-001", "Camille", "Dupont", "Direction", "Directrice Générale", "CDI", 6500.0},
        {"EMP-002", "Thomas", "Girard", "Commercial", "Responsable Grands Comptes", "CDI", 4200.0},
        {"EMP-003", "Nadia", "Benali", "Finance", "Contrôleuse de Gestion", "CDI", 4100.0},
        {"EMP-004", "Lucas", "Martin", "Logistique", "Responsable Stocks", "CDI", 3100.0}
    };
    for (const auto& e : emps) {
        Statement st(m_db, "INSERT INTO Employees(employee_code, first_name, last_name, email, phone, department, position, contract_type, hire_date, status, indicative_salary) VALUES(?,?,?,?,?,?,?,?,?,'Actif',?);");
        st.BindText(1, e.code); st.BindText(2, e.fn); st.BindText(3, e.ln);
        st.BindText(4, Core::Utils::ToLowerUtf8(std::string(e.fn) + "." + e.ln + "@masociete.fr"));
        st.BindText(5, "06 00 00 00 00");
        st.BindText(6, e.dept); st.BindText(7, e.pos); st.BindText(8, e.ctype);
        st.BindText(9, "2024-02-01"); st.BindDouble(10, e.sal);
        st.ExecDone();
    }

    // Projects & Tasks
    Execute("INSERT INTO Projects(code, name, description, manager_name, start_date, end_date, budget, status, progress_percent) VALUES "
            "('PRJ-2026-01', 'Déploiement Atelier Lumière', 'Installation postes et formation équipe commerciale', 'Thomas Girard', '2026-10-01', '2027-01-31', 42000, 'En cours', 65),"
            "('PRJ-2026-02', 'Refonte Catalogue 2027', 'Référencement articles et mise à jour tarifs', 'Camille Dupont', '2026-11-15', '2027-02-28', 18500, 'En cours', 35);");

    Execute("INSERT INTO Tasks(project_id, title, description, assignee, priority, status, due_date, progress_percent) VALUES "
            "(1, 'Audit infrastructure réseau', 'Vérifier postes existants', 'Lucas Martin', 'Haute', 'Terminé', '2026-10-20', 100),"
            "(1, 'Livraison stations de travail', 'Préparer et expédier 8 postes', 'Lucas Martin', 'Haute', 'En cours', '2026-12-28', 60),"
            "(1, 'Session de formation utilisateurs', 'Atelier d\'une journée', 'Thomas Girard', 'Normale', 'À faire', '2027-01-18', 0),"
            "(2, 'Validation grille tarifaire', 'Contrôle des marges 2027', 'Nadia Benali', 'Haute', 'Revue', '2026-12-30', 80);");

    // Seed sample invoices & accounting entries so Dashboard KPIs and charts show live SQLite figures
    std::string y = today.substr(0, 4);
    Statement inv1(m_db, "INSERT INTO Invoices(number, doc_type, customer_id, issue_date, due_date, status, total_ht, total_vat, total_ttc, amount_paid, notes) VALUES(?, 'FACTURE', 1, ?, ?, 'Payée', 12450, 2490, 14940, 14940, 'Déploiement phase 1');");
    inv1.BindText(1, "FAC-" + y + "-0001"); inv1.BindText(2, y + "-09-12"); inv1.BindText(3, y + "-10-12");
    inv1.ExecDone();

    Statement inv2(m_db, "INSERT INTO Invoices(number, doc_type, customer_id, issue_date, due_date, status, total_ht, total_vat, total_ttc, amount_paid, notes) VALUES(?, 'FACTURE', 2, ?, ?, 'Payée', 8900, 1780, 10680, 10680, 'Équipement bureaux');");
    inv2.BindText(1, "FAC-" + y + "-0002"); inv2.BindText(2, y + "-10-18"); inv2.BindText(3, y + "-11-18");
    inv2.ExecDone();

    Statement inv3(m_db, "INSERT INTO Invoices(number, doc_type, customer_id, issue_date, due_date, status, total_ht, total_vat, total_ttc, amount_paid, notes) VALUES(?, 'FACTURE', 3, ?, ?, 'Validée', 5400, 1080, 6480, 0, 'Prestations conseil');");
    inv3.BindText(1, "FAC-" + y + "-0003"); inv3.BindText(2, today); inv3.BindText(3, Core::Utils::AddDaysISO(today, 30));
    inv3.ExecDone();

    Statement inv4(m_db, "INSERT INTO Invoices(number, doc_type, customer_id, issue_date, due_date, status, total_ht, total_vat, total_ttc, amount_paid, notes) VALUES(?, 'FACTURE', 1, ?, ?, 'En retard', 3200, 640, 3840, 0, 'Renouvellement licences');");
    inv4.BindText(1, "FAC-" + y + "-0004"); inv4.BindText(2, Core::Utils::AddDaysISO(today, -45)); inv4.BindText(3, Core::Utils::AddDaysISO(today, -15));
    inv4.ExecDone();

    // Sample Sales Order
    Statement ord1(m_db, "INSERT INTO Orders(number, customer_id, order_date, delivery_date, status, total_ht, total_vat, total_ttc, notes) VALUES(?, 2, ?, ?, 'En cours', 4250, 850, 5100, 'Commande trimestrielle');");
    ord1.BindText(1, "CMD-" + y + "-0001"); ord1.BindText(2, today); ord1.BindText(3, Core::Utils::AddDaysISO(today, 10));
    ord1.ExecDone();

    // Sample Quotes
    Statement q1(m_db, "INSERT INTO Quotes(number, customer_id, issue_date, valid_until, status, total_ht, total_vat, total_ttc, notes) VALUES(?, 4, ?, ?, 'Envoyé', 6800, 1360, 8160, 'Proposition initiale studio');");
    q1.BindText(1, "DEV-" + y + "-0001"); q1.BindText(2, today); q1.BindText(3, Core::Utils::AddDaysISO(today, 30));
    q1.ExecDone();

    // Sample Accounting Entries (balanced double-entry)
    Execute("INSERT INTO AccountingEntries(entry_date, journal_code, account_code, reference, label, debit, credit, reconciled) VALUES "
            "('" + y + "-09-12','VE','411000','FAC-" + y + "-0001','Facture Atelier Lumière',14940,0,1),"
            "('" + y + "-09-12','VE','706000','FAC-" + y + "-0001','Prestation Atelier Lumière',0,12450,1),"
            "('" + y + "-09-12','VE','445710','FAC-" + y + "-0001','TVA collectée',0,2490,1),"
            "('" + y + "-09-25','BQ','512000','REG-0001','Règlement Atelier Lumière',14940,0,1),"
            "('" + y + "-09-25','BQ','411000','REG-0001','Solde client Atelier Lumière',0,14940,1),"
            "('" + y + "-10-05','AC','601000','ACH-0001','Approvisionnement matériel',6200,0,1),"
            "('" + y + "-10-05','AC','445660','ACH-0001','TVA déductible',1240,0,1),"
            "('" + y + "-10-05','AC','401000','ACH-0001','Dette TechDistrib',0,7440,1),"
            "('" + y + "-10-18','VE','411000','FAC-" + y + "-0002','Facture Hexagone Industrie',10680,0,1),"
            "('" + y + "-10-18','VE','707000','FAC-" + y + "-0002','Vente matériel Hexagone',0,8900,1),"
            "('" + y + "-10-18','VE','445710','FAC-" + y + "-0002','TVA collectée',0,1780,1),"
            "('" + y + "-10-28','BQ','512000','REG-0002','Règlement Hexagone',10680,0,1),"
            "('" + y + "-10-28','BQ','411000','REG-0002','Solde client Hexagone',0,10680,1),"
            "('" + y + "-11-01','AC','613000','LOY-1126','Loyer bureaux',2800,0,1),"
            "('" + y + "-11-01','AC','512000','LOY-1126','Paiement loyer',0,2800,1),"
            "('" + y + "-11-28','OD','641000','SAL-1126','Charges salariales indicatives',17900,0,1),"
            "('" + y + "-11-28','OD','512000','SAL-1126','Virement salaires',0,17900,1);");

    LogActivity("système", "Initialisation", "Données de démonstration", "Jeu de données initial inséré dans SQLite.");
    tx.Commit();
    return Core::VoidResult::Success();
}

Core::VoidResult Database::BackupTo(const std::string& destPath) {
    if (!m_db) return Core::VoidResult::Failure("Base fermée");
    sqlite3* dest = nullptr;
    if (sqlite3_open(destPath.c_str(), &dest) != SQLITE_OK) {
        if (dest) sqlite3_close(dest);
        return Core::VoidResult::Failure("Impossible de créer le fichier de sauvegarde");
    }
    sqlite3_backup* b = sqlite3_backup_init(dest, "main", m_db, "main");
    if (!b) {
        sqlite3_close(dest);
        return Core::VoidResult::Failure("Échec initialisation sauvegarde SQLite");
    }
    sqlite3_backup_step(b, -1);
    sqlite3_backup_finish(b);
    int rc = sqlite3_errcode(dest);
    sqlite3_close(dest);
    if (rc != SQLITE_OK) return Core::VoidResult::Failure("Erreur pendant la sauvegarde SQLite");
    return Core::VoidResult::Success();
}

Core::VoidResult Database::RestoreFrom(const std::string& srcPath) {
    if (!m_db) return Core::VoidResult::Failure("Base fermée");
    sqlite3* src = nullptr;
    if (sqlite3_open_v2(srcPath.c_str(), &src, SQLITE_OPEN_READONLY, nullptr) != SQLITE_OK) {
        if (src) sqlite3_close(src);
        return Core::VoidResult::Failure("Impossible d'ouvrir le fichier de sauvegarde");
    }
    sqlite3_backup* b = sqlite3_backup_init(m_db, "main", src, "main");
    if (!b) {
        sqlite3_close(src);
        return Core::VoidResult::Failure("Échec initialisation restauration SQLite");
    }
    sqlite3_backup_step(b, -1);
    sqlite3_backup_finish(b);
    int rc = sqlite3_errcode(m_db);
    sqlite3_close(src);
    if (rc != SQLITE_OK) return Core::VoidResult::Failure("Erreur pendant la restauration SQLite");
    return Core::VoidResult::Success();
}

void Database::LogActivity(const std::string& username, const std::string& module, const std::string& action, const std::string& details) {
    Statement st(m_db, "INSERT INTO ActivityLogs(timestamp, username, module, action, details) VALUES(?, ?, ?, ?, ?);");
    st.BindText(1, Core::Utils::CurrentDateTimeISO());
    st.BindText(2, username.empty() ? "système" : username);
    st.BindText(3, module);
    st.BindText(4, action);
    st.BindText(5, details);
    st.ExecDone();
}

std::vector<Core::ActivityLog> Database::GetRecentActivities(int limit) {
    std::vector<Core::ActivityLog> out;
    Statement st(m_db, "SELECT id, timestamp, username, module, action, details FROM ActivityLogs ORDER BY id DESC LIMIT ?;");
    st.BindInt(1, limit);
    while (st.Step()) {
        Core::ActivityLog a;
        a.id = st.ColInt64(0);
        a.timestamp = st.ColText(1);
        a.username = st.ColText(2);
        a.module = st.ColText(3);
        a.action = st.ColText(4);
        a.details = st.ColText(5);
        out.push_back(std::move(a));
    }
    return out;
}

void Database::PushNotification(const std::string& level, const std::string& title, const std::string& message) {
    Statement st(m_db, "INSERT INTO Notifications(level, title, message, is_read, created_at) VALUES(?, ?, ?, 0, ?);");
    st.BindText(1, level);
    st.BindText(2, title);
    st.BindText(3, message);
    st.BindText(4, Core::Utils::CurrentDateTimeISO());
    st.ExecDone();
}

std::vector<Core::NotificationItem> Database::GetNotifications(bool unreadOnly, int limit) {
    std::vector<Core::NotificationItem> out;
    std::string sql = unreadOnly
        ? "SELECT id, level, title, message, is_read, created_at FROM Notifications WHERE is_read = 0 ORDER BY id DESC LIMIT ?;"
        : "SELECT id, level, title, message, is_read, created_at FROM Notifications ORDER BY id DESC LIMIT ?;";
    Statement st(m_db, sql);
    st.BindInt(1, limit);
    while (st.Step()) {
        Core::NotificationItem n;
        n.id = st.ColInt64(0);
        n.level = st.ColText(1);
        n.title = st.ColText(2);
        n.message = st.ColText(3);
        n.isRead = st.ColInt(4) != 0;
        n.createdAt = st.ColText(5);
        out.push_back(std::move(n));
    }
    return out;
}

void Database::MarkAllNotificationsRead() {
    Execute("UPDATE Notifications SET is_read = 1 WHERE is_read = 0;");
}

std::string Database::NextDocumentNumber(const std::string& prefix, const std::string& tableName) {
    std::string year = Core::Utils::CurrentDateISO().substr(0, 4);
    std::string pattern = prefix + "-" + year + "-%";
    Statement st(m_db, "SELECT COUNT(*) FROM " + tableName + " WHERE number LIKE ?;");
    st.BindText(1, pattern);
    int count = 0;
    if (st.Step()) count = st.ColInt(0);
    std::ostringstream oss;
    oss << prefix << "-" << year << "-" << std::setw(4) << std::setfill('0') << (count + 1);
    return oss.str();
}

std::string Database::GetSetting(const std::string& key, const std::string& defaultValue) {
    Statement st(m_db, "SELECT setting_value FROM ApplicationSettings WHERE setting_key = ?;");
    st.BindText(1, key);
    if (st.Step()) return st.ColText(0);
    return defaultValue;
}

void Database::SetSetting(const std::string& key, const std::string& value) {
    Statement st(m_db, "INSERT OR REPLACE INTO ApplicationSettings(setting_key, setting_value) VALUES(?, ?);");
    st.BindText(1, key);
    st.BindText(2, value);
    st.ExecDone();
}

Core::Result<Core::User> Database::AuthenticateUser(const std::string& username, const std::string& password) {
    Statement st(m_db,
        "SELECT u.id, u.username, u.full_name, u.email, u.password_hash, u.role_id, r.code, r.name, u.active, u.last_login, u.created_at "
        "FROM Users u JOIN Roles r ON r.id = u.role_id WHERE u.username = ?;");
    st.BindText(1, username);
    if (!st.Step()) return Core::Result<Core::User>::Failure("Identifiant ou mot de passe incorrect.");

    Core::User u;
    u.id = st.ColInt64(0);
    u.username = st.ColText(1);
    u.fullName = st.ColText(2);
    u.email = st.ColText(3);
    u.passwordHash = st.ColText(4);
    u.roleId = st.ColInt64(5);
    u.roleCode = st.ColText(6);
    u.roleName = st.ColText(7);
    u.active = st.ColInt(8) != 0;
    u.lastLogin = st.ColText(9);
    u.createdAt = st.ColText(10);

    if (!u.active) return Core::Result<Core::User>::Failure("Ce compte utilisateur est désactivé.");
    if (!Security::SecurityManager::VerifyPassword(password, u.passwordHash)) {
        LogActivity(username, "Sécurité", "Échec connexion", "Mot de passe invalide");
        return Core::Result<Core::User>::Failure("Identifiant ou mot de passe incorrect.");
    }

    std::string now = Core::Utils::CurrentDateTimeISO();
    Statement upd(m_db, "UPDATE Users SET last_login = ? WHERE id = ?;");
    upd.BindText(1, now);
    upd.BindInt64(2, u.id);
    upd.ExecDone();
    u.lastLogin = now;
    u.passwordHash.clear();

    LogActivity(u.username, "Sécurité", "Connexion", "Ouverture de session réussie");
    return Core::Result<Core::User>::Success(u);
}

std::vector<Core::User> Database::ListUsers() {
    std::vector<Core::User> out;
    Statement st(m_db,
        "SELECT u.id, u.username, u.full_name, u.email, u.role_id, r.code, r.name, u.active, u.last_login, u.created_at "
        "FROM Users u JOIN Roles r ON r.id = u.role_id ORDER BY u.id;");
    while (st.Step()) {
        Core::User u;
        u.id = st.ColInt64(0);
        u.username = st.ColText(1);
        u.fullName = st.ColText(2);
        u.email = st.ColText(3);
        u.roleId = st.ColInt64(4);
        u.roleCode = st.ColText(5);
        u.roleName = st.ColText(6);
        u.active = st.ColInt(7) != 0;
        u.lastLogin = st.ColText(8);
        u.createdAt = st.ColText(9);
        out.push_back(std::move(u));
    }
    return out;
}

std::vector<Core::Role> Database::ListRoles() {
    std::vector<Core::Role> out;
    Statement st(m_db, "SELECT id, code, name, description FROM Roles ORDER BY id;");
    while (st.Step()) {
        Core::Role r;
        r.id = st.ColInt64(0);
        r.code = st.ColText(1);
        r.name = st.ColText(2);
        r.description = st.ColText(3);
        out.push_back(std::move(r));
    }
    return out;
}

Core::Result<int64_t> Database::CreateUser(const Core::User& user, const std::string& plainPassword) {
    if (user.username.empty() || plainPassword.size() < 6) {
        return Core::Result<int64_t>::Failure("Identifiant requis et mot de passe d'au moins 6 caractères.");
    }
    int64_t roleId = user.roleId;
    if (roleId == 0 && !user.roleCode.empty()) {
        Statement rs(m_db, "SELECT id FROM Roles WHERE code = ?;");
        rs.BindText(1, user.roleCode);
        if (rs.Step()) roleId = rs.ColInt64(0);
    }
    if (roleId == 0) return Core::Result<int64_t>::Failure("Rôle invalide.");

    std::string hash = Security::SecurityManager::HashPassword(plainPassword);
    Statement st(m_db, "INSERT INTO Users(username, full_name, email, password_hash, role_id, active, created_at) VALUES(?,?,?,?,?,?,?);");
    st.BindText(1, user.username);
    st.BindText(2, user.fullName);
    st.BindText(3, user.email);
    st.BindText(4, hash);
    st.BindInt64(5, roleId);
    st.BindInt(6, user.active ? 1 : 0);
    st.BindText(7, Core::Utils::CurrentDateTimeISO());
    if (!st.ExecDone()) return Core::Result<int64_t>::Failure("Impossible de créer l'utilisateur: " + LastError());
    return Core::Result<int64_t>::Success(LastInsertRowId());
}

Core::VoidResult Database::UpdateUser(const Core::User& user, const std::string& newPasswordOpt) {
    int64_t roleId = user.roleId;
    if (roleId == 0 && !user.roleCode.empty()) {
        Statement rs(m_db, "SELECT id FROM Roles WHERE code = ?;");
        rs.BindText(1, user.roleCode);
        if (rs.Step()) roleId = rs.ColInt64(0);
    }
    if (!newPasswordOpt.empty()) {
        std::string hash = Security::SecurityManager::HashPassword(newPasswordOpt);
        Statement st(m_db, "UPDATE Users SET full_name=?, email=?, role_id=?, active=?, password_hash=? WHERE id=?;");
        st.BindText(1, user.fullName);
        st.BindText(2, user.email);
        st.BindInt64(3, roleId);
        st.BindInt(4, user.active ? 1 : 0);
        st.BindText(5, hash);
        st.BindInt64(6, user.id);
        if (!st.ExecDone()) return Core::VoidResult::Failure(LastError());
    } else {
        Statement st(m_db, "UPDATE Users SET full_name=?, email=?, role_id=?, active=? WHERE id=?;");
        st.BindText(1, user.fullName);
        st.BindText(2, user.email);
        st.BindInt64(3, roleId);
        st.BindInt(4, user.active ? 1 : 0);
        st.BindInt64(5, user.id);
        if (!st.ExecDone()) return Core::VoidResult::Failure(LastError());
    }
    return Core::VoidResult::Success();
}

Core::VoidResult Database::DeleteUser(int64_t userId) {
    Statement st(m_db, "DELETE FROM Users WHERE id = ? AND username != 'admin';");
    st.BindInt64(1, userId);
    if (!st.ExecDone()) return Core::VoidResult::Failure(LastError());
    return Core::VoidResult::Success();
}

} // namespace MyERP::Data
