#include "MyERP/UI/MainWindow.h"
#include "MyERP/Core/Utils.h"
#include "MyERP/Core/Config.h"
#include "MyERP/Reporting/ReportingService.h"
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <functional>
#include <sstream>

namespace MyERP::UI {

namespace {
struct NavEntry {
    Core::ModuleId id;
    const char* label;
    const char* glyph;
};

const NavEntry kNavItems[] = {
    {Core::ModuleId::Dashboard,  "Tableau de bord",        "◈"},
    {Core::ModuleId::Customers,  "Clients (CRM)",          "◎"},
    {Core::ModuleId::Sales,      "Ventes & Devis",         "▤"},
    {Core::ModuleId::Invoicing,  "Facturation",            "▤"},
    {Core::ModuleId::Purchases,  "Fournisseurs & Achats",  "⇄"},
    {Core::ModuleId::Inventory,  "Stocks",                 "⬡"},
    {Core::ModuleId::Accounting, "Comptabilité & Finances","∑"},
    {Core::ModuleId::HR,         "Ressources humaines",    "◉"},
    {Core::ModuleId::Projects,   "Projets & Tâches",       "▦"},
    {Core::ModuleId::Documents,  "Gestion documentaire",   "❐"},
    {Core::ModuleId::Users,      "Utilisateurs & Droits",  "⚿"},
    {Core::ModuleId::Reports,    "Rapports & Stats",       "▤"},
    {Core::ModuleId::Settings,   "Paramètres",             "⚙"}
};

constexpr int IDC_GLOBAL_SEARCH = 3001;
constexpr int IDC_SEARCH_BTN    = 3002;
constexpr int IDC_THEME_BTN     = 3003;
constexpr int IDC_NOTIF_BTN     = 3004;
constexpr int IDC_LIST_VIEW     = 3005;
constexpr int IDC_ACTION_BASE   = 3010;

std::string ModuleTitle(Core::ModuleId m) {
    for (const auto& n : kNavItems) if (n.id == m) return n.label;
    return "My ERP Pro";
}

struct FormDialogState {
    std::vector<HWND> edits;
    std::vector<std::string>* values = nullptr;
    std::function<bool(const std::vector<std::string>&)> onSubmit;
    bool done = false;
    bool ok = false;
    HFONT font = nullptr;
};

LRESULT CALLBACK FormWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    auto* st = reinterpret_cast<FormDialogState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
        case WM_CREATE: {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
            st = reinterpret_cast<FormDialogState*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
            return 0;
        }
        case WM_COMMAND: {
            int id = LOWORD(wp);
            if (id == 1 && st) {
                st->values->clear();
                for (HWND ed : st->edits) {
                    wchar_t buf[512]{};
                    GetWindowTextW(ed, buf, 512);
                    st->values->push_back(Core::Utils::WideToUtf8(buf));
                }
                if (!st->onSubmit || st->onSubmit(*st->values)) {
                    st->ok = true;
                    st->done = true;
                    DestroyWindow(hwnd);
                }
                return 0;
            }
            if (id == 2 && st) {
                st->done = true;
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        }
        case WM_CTLCOLORSTATIC: {
            SetBkMode(reinterpret_cast<HDC>(wp), TRANSPARENT);
            return reinterpret_cast<LRESULT>(GetStockObject(WHITE_BRUSH));
        }
        case WM_DESTROY:
            if (st) st->done = true;
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
} // namespace

MainWindow::MainWindow(HINSTANCE hInstance, Data::Database& db, Security::SecurityManager& security,
                       Inventory::InventoryService& inventory, Sales::SalesService& sales,
                       Accounting::AccountingService& accounting, HR::HRService& hr,
                       Business::BusinessService& business, Core::CompanySettings& settings)
    : m_hInstance(hInstance), m_db(db), m_security(security), m_inventory(inventory),
      m_sales(sales), m_accounting(accounting), m_hr(hr), m_business(business), m_settings(settings) {
    m_theme = (m_settings.theme == "dark") ? ThemePalette::Dark(m_settings.accentHex) : ThemePalette::Light(m_settings.accentHex);
}

MainWindow::~MainWindow() {
    if (m_hFontUI) DeleteObject(m_hFontUI);
}

bool MainWindow::Create() {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProcStatic;
    wc.hInstance = m_hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = L"MyERPPro_MainWindowClass";
    RegisterClassExW(&wc);

    m_hwnd = CreateWindowExW(0, wc.lpszClassName, L"My ERP Pro — Progiciel de Gestion Intégré",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1440, 880,
        nullptr, nullptr, m_hInstance, this);
    if (!m_hwnd) return false;

    m_d2d.Initialize(m_hwnd);
    CreateControls();
    ShowWindow(m_hwnd, SW_SHOW);
    UpdateWindow(m_hwnd);
    SwitchModule(Core::ModuleId::Dashboard);
    return true;
}

int MainWindow::RunMessageLoop() {
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

LRESULT CALLBACK MainWindow::WndProcStatic(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    MainWindow* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        self = reinterpret_cast<MainWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    } else {
        self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }
    return self ? self->HandleMessage(hwnd, msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
}

void MainWindow::CreateControls() {
    m_hFontUI = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");

    m_hSearchEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 100, 30,
        m_hwnd, reinterpret_cast<HMENU>(IDC_GLOBAL_SEARCH), m_hInstance, nullptr);
    SendMessageW(m_hSearchEdit, WM_SETFONT, reinterpret_cast<WPARAM>(m_hFontUI), TRUE);
    SendMessageW(m_hSearchEdit, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(L"Recherche globale (clients, factures, produits, projets...)"));

    m_hSearchBtn = CreateWindowW(L"BUTTON", L"Rechercher", WS_CHILD | WS_VISIBLE,
        0, 0, 100, 30, m_hwnd, reinterpret_cast<HMENU>(IDC_SEARCH_BTN), m_hInstance, nullptr);
    SendMessageW(m_hSearchBtn, WM_SETFONT, reinterpret_cast<WPARAM>(m_hFontUI), TRUE);

    m_hThemeBtn = CreateWindowW(L"BUTTON", m_theme.dark ? L"Mode clair" : L"Mode sombre", WS_CHILD | WS_VISIBLE,
        0, 0, 100, 30, m_hwnd, reinterpret_cast<HMENU>(IDC_THEME_BTN), m_hInstance, nullptr);
    SendMessageW(m_hThemeBtn, WM_SETFONT, reinterpret_cast<WPARAM>(m_hFontUI), TRUE);

    m_hNotifBtn = CreateWindowW(L"BUTTON", L"Alertes", WS_CHILD | WS_VISIBLE,
        0, 0, 80, 30, m_hwnd, reinterpret_cast<HMENU>(IDC_NOTIF_BTN), m_hInstance, nullptr);
    SendMessageW(m_hNotifBtn, WM_SETFONT, reinterpret_cast<WPARAM>(m_hFontUI), TRUE);

    for (int i = 0; i < 4; ++i) {
        m_hActionBtns[i] = CreateWindowW(L"BUTTON", L"Action", WS_CHILD,
            0, 0, 140, 32, m_hwnd, reinterpret_cast<HMENU>(IDC_ACTION_BASE + i), m_hInstance, nullptr);
        SendMessageW(m_hActionBtns[i], WM_SETFONT, reinterpret_cast<WPARAM>(m_hFontUI), TRUE);
    }

    m_hList = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
        WS_CHILD | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        0, 0, 400, 300, m_hwnd, reinterpret_cast<HMENU>(IDC_LIST_VIEW), m_hInstance, nullptr);
    ListView_SetExtendedListViewStyle(m_hList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
    SendMessageW(m_hList, WM_SETFONT, reinterpret_cast<WPARAM>(m_hFontUI), TRUE);
}

void MainWindow::LayoutControls(int w, int h) {
    int sb = static_cast<int>(kSidebarWidth);
    int hh = static_cast<int>(kHeaderHeight);

    MoveWindow(m_hSearchEdit, sb + 24, 16, std::max(180, w - sb - 430), 30, TRUE);
    MoveWindow(m_hSearchBtn, w - 394, 16, 102, 30, TRUE);
    MoveWindow(m_hThemeBtn, w - 284, 16, 104, 30, TRUE);
    MoveWindow(m_hNotifBtn, w - 172, 16, 76, 30, TRUE);

    int bx = sb + 24;
    for (int i = 0; i < 4; ++i) {
        MoveWindow(m_hActionBtns[i], bx, hh + 56, 152, 32, TRUE);
        bx += 162;
    }

    if (m_currentModule == Core::ModuleId::Dashboard) {
        ShowWindow(m_hList, SW_HIDE);
        for (int i = 0; i < 4; ++i) ShowWindow(m_hActionBtns[i], SW_HIDE);
    } else {
        ShowWindow(m_hList, SW_SHOW);
        MoveWindow(m_hList, sb + 24, hh + 102, std::max(200, w - sb - 48), std::max(120, h - hh - 126), TRUE);
    }
}

void MainWindow::FillListColumns(const std::vector<std::wstring>& cols, const std::vector<int>& widths) {
    ListView_DeleteAllItems(m_hList);
    while (ListView_DeleteColumn(m_hList, 0)) {}
    m_lastHeaders.clear();
    m_lastRows.clear();
    m_lastRowIds.clear();

    for (size_t i = 0; i < cols.size(); ++i) {
        LVCOLUMNW lvc{};
        lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
        lvc.cx = (i < widths.size()) ? widths[i] : 140;
        lvc.pszText = const_cast<LPWSTR>(cols[i].c_str());
        ListView_InsertColumn(m_hList, static_cast<int>(i), &lvc);
        m_lastHeaders.push_back(Core::Utils::WideToUtf8(cols[i]));
    }
}

void MainWindow::AddListRow(const std::vector<std::string>& vals) {
    int idx = ListView_GetItemCount(m_hList);
    LVITEMW item{};
    item.mask = LVIF_TEXT;
    item.iItem = idx;
    std::wstring first = vals.empty() ? L"" : Core::Utils::Utf8ToWide(vals[0]);
    item.pszText = first.data();
    ListView_InsertItem(m_hList, &item);
    for (size_t c = 1; c < vals.size(); ++c) {
        std::wstring sub = Core::Utils::Utf8ToWide(vals[c]);
        ListView_SetItemText(m_hList, idx, static_cast<int>(c), sub.data());
    }
    m_lastRows.push_back(vals);
}

int MainWindow::GetSelectedRowIndex() const {
    return ListView_GetNextItem(m_hList, -1, LVNI_SELECTED);
}

std::string MainWindow::GetSelectedFirstCell() const {
    int row = GetSelectedRowIndex();
    if (row < 0) return {};
    wchar_t buf[256]{};
    ListView_GetItemText(m_hList, row, 0, buf, 256);
    return Core::Utils::WideToUtf8(buf);
}

void MainWindow::SwitchModule(Core::ModuleId mod) {
    if (!m_security.CanAccess(mod, Core::PermissionAction::View)) {
        MessageBoxW(m_hwnd, L"Accès refusé : votre rôle ne dispose pas des droits requis pour ce module.",
                    L"Sécurité — My ERP Pro", MB_ICONWARNING | MB_OK);
        return;
    }
    m_currentModule = mod;
    RefreshCurrentView();
    RECT rc{}; GetClientRect(m_hwnd, &rc);
    LayoutControls(rc.right - rc.left, rc.bottom - rc.top);
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

void MainWindow::RefreshCurrentView() {
    auto setBtns = [&](const std::vector<std::wstring>& labels) {
        for (int i = 0; i < 4; ++i) {
            if (i < static_cast<int>(labels.size())) {
                SetWindowTextW(m_hActionBtns[i], labels[i].c_str());
                ShowWindow(m_hActionBtns[i], SW_SHOW);
            } else {
                ShowWindow(m_hActionBtns[i], SW_HIDE);
            }
        }
    };

    switch (m_currentModule) {
        case Core::ModuleId::Dashboard:
            m_cachedStats = m_business.ComputeDashboardStats();
            break;

        case Core::ModuleId::Customers:
            setBtns({L"+ Nouveau client", L"+ Interaction", L"Supprimer", L"Exporter CSV"});
            FillListColumns({L"Code", L"Société", L"Contact", L"Catégorie", L"Email", L"Téléphone", L"Ville", L"SIRET"},
                            {85, 200, 150, 95, 200, 130, 110, 135});
            for (const auto& c : m_sales.ListCustomers()) {
                m_lastRowIds.push_back(c.id);
                AddListRow({c.code, c.companyName, c.contactName, c.category, c.email, c.phone, c.city, c.siret});
            }
            break;

        case Core::ModuleId::Sales:
            setBtns({L"+ Nouveau devis", L"Devis -> Commande", L"Voir commandes", L"Exporter CSV"});
            FillListColumns({L"Numéro", L"Client", L"Émission", L"Validité", L"Statut", L"Total HT", L"TVA", L"Total TTC"},
                            {135, 220, 110, 110, 115, 115, 100, 120});
            for (const auto& q : m_sales.ListQuotes()) {
                m_lastRowIds.push_back(q.id);
                AddListRow({q.number, q.customerName, Core::Utils::FormatDateFR(q.issueDate),
                            Core::Utils::FormatDateFR(q.validUntil), q.status,
                            Core::Utils::FormatMoney(q.totalHT), Core::Utils::FormatMoney(q.totalVAT),
                            Core::Utils::FormatMoney(q.totalTTC)});
            }
            break;

        case Core::ModuleId::Invoicing:
            setBtns({L"+ Nouvelle facture", L"Valider / Régler", L"Générer PDF", L"Créer avoir"});
            FillListColumns({L"Numéro", L"Type", L"Client", L"Émission", L"Échéance", L"Statut", L"Total TTC", L"Payé"},
                            {130, 85, 200, 105, 105, 130, 115, 115});
            for (const auto& inv : m_sales.ListInvoices()) {
                m_lastRowIds.push_back(inv.id);
                AddListRow({inv.number, inv.docType, inv.customerName,
                            Core::Utils::FormatDateFR(inv.issueDate), Core::Utils::FormatDateFR(inv.dueDate),
                            inv.status, Core::Utils::FormatMoney(inv.totalTTC), Core::Utils::FormatMoney(inv.amountPaid)});
            }
            break;

        case Core::ModuleId::Purchases:
            setBtns({L"+ Fournisseur", L"+ Cmd achat", L"Réceptionner -> Stock", L"Exporter CSV"});
            FillListColumns({L"N° Commande", L"Fournisseur", L"Date", L"Attendu", L"Statut", L"Total HT", L"Total TTC"},
                            {135, 230, 110, 110, 120, 120, 120});
            for (const auto& po : m_business.ListPurchaseOrders()) {
                m_lastRowIds.push_back(po.id);
                AddListRow({po.number, po.supplierName, Core::Utils::FormatDateFR(po.orderDate),
                            Core::Utils::FormatDateFR(po.expectedDate), po.status,
                            Core::Utils::FormatMoney(po.totalHT), Core::Utils::FormatMoney(po.totalTTC)});
            }
            break;

        case Core::ModuleId::Inventory:
            setBtns({L"+ Nouvel article", L"Entrée stock", L"Sortie stock", L"Exporter CSV"});
            FillListColumns({L"SKU", L"Désignation", L"Catégorie", L"Achat HT", L"Vente HT", L"Stock", L"Seuil", L"Statut"},
                            {105, 235, 140, 105, 105, 80, 75, 110});
            for (const auto& p : m_inventory.ListProducts()) {
                m_lastRowIds.push_back(p.id);
                std::string st = (p.quantity <= p.alertThreshold) ? "ALERTE" : "OK";
                AddListRow({p.sku, p.name, p.categoryName, Core::Utils::FormatMoney(p.purchasePrice),
                            Core::Utils::FormatMoney(p.salePrice), std::to_string(p.quantity),
                            std::to_string(p.alertThreshold), st});
            }
            break;

        case Core::ModuleId::Accounting:
            setBtns({L"+ Écriture OD", L"Balance", L"Bilan / Résultat", L"Exporter CSV"});
            FillListColumns({L"Date", L"Journal", L"Compte", L"Référence", L"Libellé", L"Débit", L"Crédit", L"Pointé"},
                            {105, 70, 95, 130, 250, 115, 115, 75});
            for (const auto& e : m_accounting.ListEntries()) {
                m_lastRowIds.push_back(e.id);
                AddListRow({Core::Utils::FormatDateFR(e.entryDate), e.journalCode, e.accountCode,
                            e.reference, e.label, Core::Utils::FormatMoney(e.debit),
                            Core::Utils::FormatMoney(e.credit), e.reconciled ? "Oui" : "Non"});
            }
            break;

        case Core::ModuleId::HR:
            setBtns({L"+ Salarié", L"+ Demande congé", L"Voir congés", L"Exporter CSV"});
            FillListColumns({L"Matricule", L"Nom", L"Prénom", L"Service", L"Poste", L"Contrat", L"Entrée", L"Statut"},
                            {95, 130, 125, 135, 200, 90, 105, 95});
            for (const auto& e : m_hr.ListEmployees()) {
                m_lastRowIds.push_back(e.id);
                AddListRow({e.employeeCode, e.lastName, e.firstName, e.department, e.position,
                            e.contractType, Core::Utils::FormatDateFR(e.hireDate), e.status});
            }
            break;

        case Core::ModuleId::Projects:
            setBtns({L"+ Nouveau projet", L"+ Tâche", L"Vue Tâches/Kanban", L"Avancer statut"});
            FillListColumns({L"Code", L"Projet", L"Responsable", L"Début", L"Fin", L"Budget", L"Statut", L"Prog."},
                            {115, 240, 160, 105, 105, 120, 110, 80});
            for (const auto& p : m_business.ListProjects()) {
                m_lastRowIds.push_back(p.id);
                AddListRow({p.code, p.name, p.managerName, Core::Utils::FormatDateFR(p.startDate),
                            Core::Utils::FormatDateFR(p.endDate), Core::Utils::FormatMoney(p.budget),
                            p.status, std::to_string(p.progressPercent) + " %"});
            }
            break;

        case Core::ModuleId::Documents:
            setBtns({L"+ Importer fichier", L"Ouvrir dossier", L"Supprimer", L"Exporter JSON"});
            FillListColumns({L"Titre", L"Catégorie", L"Fichier", L"Taille", L"Date", L"Par"},
                            {230, 120, 240, 100, 150, 120});
            for (const auto& d : m_business.ListDocuments()) {
                m_lastRowIds.push_back(d.id);
                AddListRow({d.title, d.category, d.originalName,
                            std::to_string(d.sizeBytes / 1024) + " Ko", d.uploadedAt, d.uploadedBy});
            }
            break;

        case Core::ModuleId::Users:
            setBtns({L"+ Utilisateur", L"Supprimer", L"Journal d'audit", L"Actualiser"});
            FillListColumns({L"Identifiant", L"Nom complet", L"Email", L"Rôle", L"Actif", L"Dernière connexion"},
                            {130, 210, 220, 160, 80, 180});
            for (const auto& u : m_db.ListUsers()) {
                m_lastRowIds.push_back(u.id);
                AddListRow({u.username, u.fullName, u.email, u.roleName, u.active ? "Oui" : "Non", u.lastLogin});
            }
            break;

        case Core::ModuleId::Reports:
            setBtns({L"Rapport PDF", L"Exporter CSV", L"Exporter JSON", L"Actualiser"});
            FillListColumns({L"Indicateur", L"Valeur calculée", L"Source"}, {280, 220, 260});
            {
                auto stats = m_business.ComputeDashboardStats();
                AddListRow({"Chiffre d'affaires HT cumulé", Core::Utils::FormatMoney(stats.totalRevenue), "Table Invoices"});
                AddListRow({"Ventes HT du mois en cours", Core::Utils::FormatMoney(stats.monthSales), "Table Invoices"});
                AddListRow({"Dépenses / Charges totales", Core::Utils::FormatMoney(stats.totalExpenses), "Table AccountingEntries (classe 6)"});
                AddListRow({"Résultat net indicatif", Core::Utils::FormatMoney(stats.netProfit), "Produits - Charges"});
                AddListRow({"Trésorerie disponible (512)", Core::Utils::FormatMoney(stats.cashBalance), "Table AccountingEntries (512/530)"});
                AddListRow({"Valorisation du stock", Core::Utils::FormatMoney(stats.stockValue), "Table Products"});
                AddListRow({"Alertes rupture / stock bas", std::to_string(stats.stockAlerts), "Table Products"});
                AddListRow({"Nombre de clients", std::to_string(stats.customerCount), "Table Customers"});
                AddListRow({"Nombre de fournisseurs", std::to_string(stats.supplierCount), "Table Suppliers"});
                AddListRow({"Commandes en cours", std::to_string(stats.openOrders), "Table Orders"});
                AddListRow({"Factures en attente / impayées", std::to_string(stats.pendingInvoices), "Table Invoices"});
            }
            break;

        case Core::ModuleId::Settings:
            setBtns({L"Modifier société", L"Sauvegarder BDD", L"Restaurer BDD", L"Ouvrir AppData"});
            FillListColumns({L"Paramètre", L"Valeur actuelle"}, {280, 520});
            AddListRow({"Raison sociale", m_settings.name});
            AddListRow({"Forme juridique", m_settings.legalForm});
            AddListRow({"SIRET", m_settings.siret});
            AddListRow({"N° TVA Intracommunautaire", m_settings.vatNumber});
            AddListRow({"Adresse", m_settings.address + ", " + m_settings.postalCode + " " + m_settings.city});
            AddListRow({"Téléphone / Email", m_settings.phone + " | " + m_settings.email});
            AddListRow({"Devise / TVA par défaut", m_settings.currency + " (" + m_settings.currencySymbol + ") | " + Core::Utils::FormatPercent(m_settings.defaultVatRate)});
            AddListRow({"Thème / Couleur d'accent", m_settings.theme + " | " + m_settings.accentHex});
            AddListRow({"Base de données SQLite", m_db.Path()});
            AddListRow({"Dossier documents GED", Core::Utils::GetDocumentsDir()});
            AddListRow({"Note conformité", "E-facturation & comptabilité : architecture prête, non certifiée PDP/PPF."});
            break;
    }
}

void MainWindow::ShowSimpleFormDialog(const std::wstring& title, const std::vector<std::wstring>& labels,
                                      std::vector<std::string>& values, std::function<bool(const std::vector<std::string>&)> onSubmit) {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = FormWndProc;
    wc.hInstance = m_hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(GetStockObject(WHITE_BRUSH));
    wc.lpszClassName = L"MyERPPro_FormDlg";
    RegisterClassExW(&wc);

    FormDialogState st;
    st.values = &values;
    st.onSubmit = std::move(onSubmit);
    st.font = m_hFontUI;

    int height = 120 + static_cast<int>(labels.size()) * 58;
    int width = 460;
    RECT parentRc{}; GetWindowRect(m_hwnd, &parentRc);
    int x = parentRc.left + (parentRc.right - parentRc.left - width) / 2;
    int y = parentRc.top + (parentRc.bottom - parentRc.top - height) / 2;

    HWND dlg = CreateWindowExW(WS_EX_DLGMODALFRAME, wc.lpszClassName, title.c_str(),
        WS_CAPTION | WS_SYSMENU, x, y, width, height, m_hwnd, nullptr, m_hInstance, &st);
    if (!dlg) return;

    int curY = 20;
    for (size_t i = 0; i < labels.size(); ++i) {
        HWND lbl = CreateWindowW(L"STATIC", labels[i].c_str(), WS_CHILD | WS_VISIBLE, 24, curY, 390, 20, dlg, nullptr, m_hInstance, nullptr);
        SendMessageW(lbl, WM_SETFONT, reinterpret_cast<WPARAM>(m_hFontUI), TRUE);
        std::wstring initVal = (i < values.size()) ? Core::Utils::Utf8ToWide(values[i]) : L"";
        HWND ed = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", initVal.c_str(),
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, 24, curY + 22, 396, 28, dlg, nullptr, m_hInstance, nullptr);
        SendMessageW(ed, WM_SETFONT, reinterpret_cast<WPARAM>(m_hFontUI), TRUE);
        st.edits.push_back(ed);
        curY += 58;
    }
    HWND bOk = CreateWindowW(L"BUTTON", L"Enregistrer", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 250, curY + 6, 170, 34, dlg, reinterpret_cast<HMENU>(1), m_hInstance, nullptr);
    HWND bNo = CreateWindowW(L"BUTTON", L"Annuler", WS_CHILD | WS_VISIBLE, 24, curY + 6, 130, 34, dlg, reinterpret_cast<HMENU>(2), m_hInstance, nullptr);
    SendMessageW(bOk, WM_SETFONT, reinterpret_cast<WPARAM>(m_hFontUI), TRUE);
    SendMessageW(bNo, WM_SETFONT, reinterpret_cast<WPARAM>(m_hFontUI), TRUE);

    EnableWindow(m_hwnd, FALSE);
    ShowWindow(dlg, SW_SHOW);
    MSG msg{};
    while (!st.done && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(dlg, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    EnableWindow(m_hwnd, TRUE);
    SetForegroundWindow(m_hwnd);
}

void MainWindow::ExportCurrentTableCsv(const std::string& defaultName) {
    std::string path = Core::Utils::GetExportsDir() + "\\" + defaultName + "_" + Core::Utils::CurrentDateISO() + ".csv";
    auto res = Reporting::ReportingService::ExportTableCsv(path, m_lastHeaders, m_lastRows);
    if (res.ok) {
        MessageBoxW(m_hwnd, Core::Utils::Utf8ToWide("Export CSV réussi :\n" + path).c_str(), L"Export CSV", MB_ICONINFORMATION);
    } else {
        MessageBoxW(m_hwnd, Core::Utils::Utf8ToWide(res.error).c_str(), L"Erreur Export", MB_ICONERROR);
    }
}

void MainWindow::ExportCurrentTablePdf(const std::string& defaultName, const std::string& title) {
    std::string path = Core::Utils::GetExportsDir() + "\\" + defaultName + "_" + Core::Utils::CurrentDateISO() + ".pdf";
    std::vector<std::string> lines;
    for (const auto& r : m_lastRows) {
        std::string line;
        for (size_t i = 0; i < r.size(); ++i) { if (i > 0) line += " | "; line += r[i]; }
        lines.push_back(line);
    }
    auto res = Reporting::ReportingService::ExportSimplePdf(path, title, lines);
    if (res.ok) {
        MessageBoxW(m_hwnd, Core::Utils::Utf8ToWide("Rapport PDF généré :\n" + path).c_str(), L"Export PDF", MB_ICONINFORMATION);
    } else {
        MessageBoxW(m_hwnd, Core::Utils::Utf8ToWide(res.error).c_str(), L"Erreur PDF", MB_ICONERROR);
    }
}

void MainWindow::ExportCurrentTableJson(const std::string& defaultName, const std::string& title) {
    std::string path = Core::Utils::GetExportsDir() + "\\" + defaultName + "_" + Core::Utils::CurrentDateISO() + ".json";
    auto res = Reporting::ReportingService::ExportJson(path, title, m_lastHeaders, m_lastRows);
    if (res.ok) {
        MessageBoxW(m_hwnd, Core::Utils::Utf8ToWide("Export JSON réussi :\n" + path).c_str(), L"Export JSON", MB_ICONINFORMATION);
    } else {
        MessageBoxW(m_hwnd, Core::Utils::Utf8ToWide(res.error).c_str(), L"Erreur JSON", MB_ICONERROR);
    }
}

void MainWindow::HandleAction(int idx) {
    const std::string user = m_security.CurrentUser().username;
    int sel = GetSelectedRowIndex();
    int64_t selId = (sel >= 0 && sel < static_cast<int>(m_lastRowIds.size())) ? m_lastRowIds[sel] : 0;

    if (m_currentModule == Core::ModuleId::Customers) {
        if (idx == 0) {
            std::vector<std::string> vals(6);
            ShowSimpleFormDialog(L"Nouveau Client",
                {L"Raison sociale", L"Contact", L"Catégorie (Client/Prospect/VIP)", L"Email", L"Téléphone", L"Ville"},
                vals, [&](const std::vector<std::string>& v) {
                    Core::Customer c;
                    c.companyName = v[0]; c.contactName = v[1]; c.category = v[2].empty() ? "Client" : v[2];
                    c.email = v[3]; c.phone = v[4]; c.city = v[5];
                    auto r = m_sales.CreateCustomer(c, user);
                    if (!r.ok) { MessageBoxW(m_hwnd, Core::Utils::Utf8ToWide(r.error).c_str(), L"Erreur", MB_ICONERROR); return false; }
                    return true;
                });
            RefreshCurrentView();
        } else if (idx == 1 && selId > 0) {
            std::vector<std::string> vals = {"Appel", "", ""};
            ShowSimpleFormDialog(L"Ajouter une interaction CRM", {L"Type (Appel/Email/Réunion)", L"Objet", L"Résumé"}, vals,
                [&](const std::vector<std::string>& v) {
                    m_sales.AddInteraction({0, selId, v[0], v[1], v[2], "", user});
                    return true;
                });
        } else if (idx == 2 && selId > 0) {
            auto r = m_sales.DeleteCustomer(selId, user);
            if (!r.ok) MessageBoxW(m_hwnd, Core::Utils::Utf8ToWide(r.error).c_str(), L"Erreur", MB_ICONWARNING);
            RefreshCurrentView();
        } else if (idx == 3) {
            ExportCurrentTableCsv("clients");
        }
        return;
    }

    if (m_currentModule == Core::ModuleId::Sales) {
        if (idx == 0) {
            std::vector<std::string> vals = {"1", "Prestation conseil ERP", "1", "1200", "20"};
            ShowSimpleFormDialog(L"Nouveau devis rapide",
                {L"ID Client (voir CRM)", L"Description", L"Quantité", L"Prix unitaire HT", L"TVA (%)"},
                vals, [&](const std::vector<std::string>& v) {
                    Core::Quote q;
                    try {
                        q.customerId = std::stoll(v[0]);
                        Core::DocumentLine l;
                        l.description = v[1]; l.quantity = std::stod(v[2]);
                        l.unitPrice = std::stod(v[3]); l.vatRate = std::stod(v[4]);
                        q.lines.push_back(l);
                    } catch (...) { return false; }
                    auto r = m_sales.CreateQuote(q, user);
                    if (!r.ok) { MessageBoxW(m_hwnd, Core::Utils::Utf8ToWide(r.error).c_str(), L"Erreur", MB_ICONERROR); return false; }
                    return true;
                });
            RefreshCurrentView();
        } else if (idx == 1 && selId > 0) {
            auto r = m_sales.ConvertQuoteToOrder(selId, user);
            MessageBoxW(m_hwnd, Core::Utils::Utf8ToWide(r.ok ? "Devis converti en commande client avec succès." : r.error).c_str(),
                        L"Conversion devis", r.ok ? MB_ICONINFORMATION : MB_ICONWARNING);
            RefreshCurrentView();
        } else if (idx == 2) {
            FillListColumns({L"N° Commande", L"Client", L"Date", L"Livraison", L"Statut", L"Total TTC"},
                            {140, 230, 110, 110, 120, 120});
            for (const auto& o : m_sales.ListOrders()) {
                m_lastRowIds.push_back(o.id);
                AddListRow({o.number, o.customerName, Core::Utils::FormatDateFR(o.orderDate),
                            Core::Utils::FormatDateFR(o.deliveryDate), o.status, Core::Utils::FormatMoney(o.totalTTC)});
            }
        } else if (idx == 3) {
            ExportCurrentTableCsv("ventes");
        }
        return;
    }

    if (m_currentModule == Core::ModuleId::Invoicing) {
        if (idx == 0) {
            std::vector<std::string> vals = {"1", "Service / Produit", "1", "1000", "20"};
            ShowSimpleFormDialog(L"Nouvelle facture client",
                {L"ID Client", L"Description ligne", L"Quantité", L"Prix unitaire HT", L"TVA (%)"},
                vals, [&](const std::vector<std::string>& v) {
                    Core::Invoice inv;
                    try {
                        inv.customerId = std::stoll(v[0]);
                        Core::DocumentLine l;
                        l.description = v[1]; l.quantity = std::stod(v[2]);
                        l.unitPrice = std::stod(v[3]); l.vatRate = std::stod(v[4]);
                        inv.lines.push_back(l);
                    } catch (...) { return false; }
                    auto r = m_sales.CreateInvoice(inv, user);
                    if (!r.ok) { MessageBoxW(m_hwnd, Core::Utils::Utf8ToWide(r.error).c_str(), L"Erreur", MB_ICONERROR); return false; }
                    return true;
                });
            RefreshCurrentView();
        } else if (idx == 1 && selId > 0) {
            auto inv = m_sales.GetInvoice(selId);
            if (!inv.ok) return;
            if (inv.value.status == "Brouillon") {
                m_sales.ValidateInvoice(selId, user);
            } else {
                std::string remain = std::to_string(Core::Utils::Round2(inv.value.totalTTC - inv.value.amountPaid));
                std::vector<std::string> vals = {remain, "Virement", ""};
                ShowSimpleFormDialog(L"Enregistrer un règlement", {L"Montant (€)", L"Mode (Virement/CB/Chèque)", L"Référence"}, vals,
                    [&](const std::vector<std::string>& v) {
                        Core::Payment p;
                        p.invoiceId = selId; p.method = v[1]; p.reference = v[2];
                        try { p.amount = std::stod(v[0]); } catch (...) { return false; }
                        auto r = m_sales.RecordPayment(p, user);
                        if (!r.ok) { MessageBoxW(m_hwnd, Core::Utils::Utf8ToWide(r.error).c_str(), L"Erreur", MB_ICONERROR); return false; }
                        return true;
                    });
            }
            RefreshCurrentView();
        } else if (idx == 2 && selId > 0) {
            auto inv = m_sales.GetInvoice(selId);
            if (inv.ok) {
                auto cust = m_sales.GetCustomer(inv.value.customerId);
                std::string pdfPath = Core::Utils::GetExportsDir() + "\\" + inv.value.number + ".pdf";
                auto r = Reporting::ReportingService::ExportInvoicePdf(pdfPath, m_settings, inv.value, cust.value);
                MessageBoxW(m_hwnd, Core::Utils::Utf8ToWide(r.ok ? ("PDF facture généré :\n" + pdfPath) : r.error).c_str(),
                            L"Facture PDF", r.ok ? MB_ICONINFORMATION : MB_ICONERROR);
            }
        } else if (idx == 3 && selId > 0) {
            auto r = m_sales.CreateCreditNote(selId, "Avoir commercial", user);
            MessageBoxW(m_hwnd, Core::Utils::Utf8ToWide(r.ok ? "Avoir créé avec succès." : r.error).c_str(), L"Avoir", MB_ICONINFORMATION);
            RefreshCurrentView();
        }
        return;
    }

    if (m_currentModule == Core::ModuleId::Purchases) {
        if (idx == 0) {
            std::vector<std::string> vals(5);
            ShowSimpleFormDialog(L"Nouveau fournisseur", {L"Raison sociale", L"Contact", L"Email", L"Téléphone", L"Ville"}, vals,
                [&](const std::vector<std::string>& v) {
                    Core::Supplier s; s.companyName = v[0]; s.contactName = v[1]; s.email = v[2]; s.phone = v[3]; s.city = v[4];
                    return m_business.CreateSupplier(s, user).ok;
                });
            RefreshCurrentView();
        } else if (idx == 1) {
            std::vector<std::string> vals = {"1", "1", "Approvisionnement", "5", "200"};
            ShowSimpleFormDialog(L"Nouvelle commande fournisseur",
                {L"ID Fournisseur", L"ID Produit (Stock)", L"Description", L"Quantité", L"PU HT"}, vals,
                [&](const std::vector<std::string>& v) {
                    Core::PurchaseOrder po;
                    try {
                        po.supplierId = std::stoll(v[0]);
                        Core::DocumentLine l;
                        l.productId = std::stoll(v[1]); l.description = v[2];
                        l.quantity = std::stod(v[3]); l.unitPrice = std::stod(v[4]); l.vatRate = 20.0;
                        po.lines.push_back(l);
                    } catch (...) { return false; }
                    return m_business.CreatePurchaseOrder(po, user).ok;
                });
            RefreshCurrentView();
        } else if (idx == 2 && selId > 0) {
            auto r = m_business.ReceivePurchaseOrder(selId, user);
            MessageBoxW(m_hwnd, Core::Utils::Utf8ToWide(r.ok ? "Commande réceptionnée et stocks alimentés automatiquement." : r.error).c_str(),
                        L"Réception achat", r.ok ? MB_ICONINFORMATION : MB_ICONWARNING);
            RefreshCurrentView();
        } else if (idx == 3) {
            ExportCurrentTableCsv("achats");
        }
        return;
    }

    if (m_currentModule == Core::ModuleId::Inventory) {
        if (idx == 0) {
            std::vector<std::string> vals = {"", "", "100", "200", "10", "5"};
            ShowSimpleFormDialog(L"Nouvel article",
                {L"SKU / Référence", L"Nom", L"Prix achat HT", L"Prix vente HT", L"Quantité initiale", L"Seuil alerte"}, vals,
                [&](const std::vector<std::string>& v) {
                    Core::Product p;
                    try {
                        p.sku = v[0]; p.name = v[1]; p.purchasePrice = std::stod(v[2]);
                        p.salePrice = std::stod(v[3]); p.quantity = std::stoi(v[4]); p.alertThreshold = std::stoi(v[5]);
                    } catch (...) { return false; }
                    return m_inventory.CreateProduct(p).ok;
                });
            RefreshCurrentView();
        } else if ((idx == 1 || idx == 2) && selId > 0) {
            std::vector<std::string> vals = {"1", "Ajustement manuel"};
            bool isEntry = (idx == 1);
            ShowSimpleFormDialog(isEntry ? L"Entrée de stock" : L"Sortie de stock", {L"Quantité", L"Motif"}, vals,
                [&](const std::vector<std::string>& v) {
                    try {
                        int qty = std::stoi(v[0]);
                        auto r = m_inventory.RecordMovement(selId, isEntry ? "ENTREE" : "SORTIE", isEntry ? qty : -qty, "MANUEL", v[1], user);
                        if (!r.ok) { MessageBoxW(m_hwnd, Core::Utils::Utf8ToWide(r.error).c_str(), L"Erreur", MB_ICONWARNING); return false; }
                    } catch (...) { return false; }
                    return true;
                });
            RefreshCurrentView();
        } else if (idx == 3) {
            ExportCurrentTableCsv("stocks");
        }
        return;
    }

    if (m_currentModule == Core::ModuleId::Accounting) {
        if (idx == 0) {
            std::vector<std::string> vals = {"OD", "606000", "Fournitures bureau", "150", "0"};
            ShowSimpleFormDialog(L"Nouvelle écriture comptable", {L"Journal (VE/AC/BQ/OD)", L"Compte", L"Libellé", L"Débit (€)", L"Crédit (€)"}, vals,
                [&](const std::vector<std::string>& v) {
                    Core::AccountingEntry e;
                    try { e.journalCode = v[0]; e.accountCode = v[1]; e.label = v[2]; e.debit = std::stod(v[3]); e.credit = std::stod(v[4]); }
                    catch (...) { return false; }
                    return m_accounting.AddEntry(e, user).ok;
                });
            RefreshCurrentView();
        } else if (idx == 1) {
            FillListColumns({L"Compte", L"Intitulé", L"Total Débit", L"Total Crédit", L"Solde Débit", L"Solde Crédit"},
                            {95, 250, 125, 125, 125, 125});
            for (const auto& b : m_accounting.ComputeTrialBalance()) {
                AddListRow({b.accountCode, b.accountLabel, Core::Utils::FormatMoney(b.totalDebit),
                            Core::Utils::FormatMoney(b.totalCredit), Core::Utils::FormatMoney(b.balanceDebit),
                            Core::Utils::FormatMoney(b.balanceCredit)});
            }
        } else if (idx == 2) {
            auto s = m_accounting.ComputeFinancialSummary();
            std::ostringstream oss;
            oss << "Synthèse financière indicative (non certifiée)\n\n"
                << "Produits (Classe 7) : " << Core::Utils::FormatMoney(s.totalRevenue) << "\n"
                << "Charges (Classe 6)  : " << Core::Utils::FormatMoney(s.totalExpenses) << "\n"
                << "Résultat net        : " << Core::Utils::FormatMoney(s.netResult) << "\n\n"
                << "Trésorerie (512)    : " << Core::Utils::FormatMoney(s.cashBalance) << "\n"
                << "Créances clients    : " << Core::Utils::FormatMoney(s.receivables) << "\n"
                << "Dettes fournisseurs : " << Core::Utils::FormatMoney(s.payables);
            MessageBoxW(m_hwnd, Core::Utils::Utf8ToWide(oss.str()).c_str(), L"Bilan & Résultat indicatif", MB_ICONINFORMATION);
        } else if (idx == 3) {
            ExportCurrentTableCsv("comptabilite");
        }
        return;
    }

    if (m_currentModule == Core::ModuleId::HR) {
        if (idx == 0) {
            std::vector<std::string> vals = {"", "", "Commercial", "Chargé d'affaires", "CDI", "3200"};
            ShowSimpleFormDialog(L"Nouveau salarié", {L"Prénom", L"Nom", L"Service", L"Poste", L"Contrat", L"Salaire indicatif"}, vals,
                [&](const std::vector<std::string>& v) {
                    Core::Employee e; e.firstName = v[0]; e.lastName = v[1]; e.department = v[2];
                    e.position = v[3]; e.contractType = v[4];
                    try { e.indicativeSalary = std::stod(v[5]); } catch (...) {}
                    return m_hr.CreateEmployee(e, user).ok;
                });
            RefreshCurrentView();
        } else if (idx == 1 && selId > 0) {
            std::vector<std::string> vals = {"Congé payé", Core::Utils::CurrentDateISO(), Core::Utils::AddDaysISO(Core::Utils::CurrentDateISO(), 5), ""};
            ShowSimpleFormDialog(L"Demande de congé / absence", {L"Type", L"Date début (YYYY-MM-DD)", L"Date fin", L"Commentaire"}, vals,
                [&](const std::vector<std::string>& v) {
                    return m_hr.CreateLeaveRequest({0, selId, "", v[0], v[1], v[2], "En attente", v[3]}, user).ok;
                });
        } else if (idx == 2) {
            FillListColumns({L"Salarié", L"Type", L"Début", L"Fin", L"Statut", L"Commentaire"}, {190, 130, 110, 110, 120, 220});
            for (const auto& l : m_hr.ListLeaveRequests()) {
                AddListRow({l.employeeName, l.leaveType, Core::Utils::FormatDateFR(l.startDate), Core::Utils::FormatDateFR(l.endDate), l.status, l.comment});
            }
        } else if (idx == 3) {
            ExportCurrentTableCsv("rh_salaries");
        }
        return;
    }

    if (m_currentModule == Core::ModuleId::Projects) {
        if (idx == 0) {
            std::vector<std::string> vals = {"", "", "Camille Dupont", "15000"};
            ShowSimpleFormDialog(L"Nouveau projet", {L"Nom du projet", L"Description", L"Responsable", L"Budget (€)"}, vals,
                [&](const std::vector<std::string>& v) {
                    Core::Project p; p.name = v[0]; p.description = v[1]; p.managerName = v[2];
                    try { p.budget = std::stod(v[3]); } catch (...) {}
                    return m_business.CreateProject(p, user).ok;
                });
            RefreshCurrentView();
        } else if (idx == 1 && selId > 0) {
            std::vector<std::string> vals = {"", user, "Normale", Core::Utils::AddDaysISO(Core::Utils::CurrentDateISO(), 14)};
            ShowSimpleFormDialog(L"Nouvelle tâche", {L"Titre", L"Assigné à", L"Priorité", L"Échéance (YYYY-MM-DD)"}, vals,
                [&](const std::vector<std::string>& v) {
                    Core::ProjectTask t; t.projectId = selId; t.title = v[0]; t.assignee = v[1]; t.priority = v[2]; t.dueDate = v[3];
                    return m_business.CreateTask(t, user).ok;
                });
        } else if (idx == 2) {
            FillListColumns({L"Colonne Kanban", L"Tâche", L"Projet", L"Assigné", L"Priorité", L"Échéance", L"Prog."},
                            {120, 230, 190, 130, 95, 110, 80});
            for (const auto& t : m_business.ListTasks()) {
                m_lastRowIds.push_back(t.id);
                AddListRow({t.status, t.title, t.projectName, t.assignee, t.priority, Core::Utils::FormatDateFR(t.dueDate), std::to_string(t.progressPercent) + " %"});
            }
        } else if (idx == 3 && selId > 0) {
            m_business.UpdateTaskStatus(selId, "Terminé", user);
            RefreshCurrentView();
        }
        return;
    }

    if (m_currentModule == Core::ModuleId::Documents) {
        if (idx == 0) {
            wchar_t fileBuf[MAX_PATH]{};
            OPENFILENAMEW ofn{};
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = m_hwnd;
            ofn.lpstrFile = fileBuf;
            ofn.nMaxFile = MAX_PATH;
            ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
            if (GetOpenFileNameW(&ofn)) {
                auto r = m_business.ImportDocument(Core::Utils::WideToUtf8(fileBuf), "", "Autre", "", 0, user);
                MessageBoxW(m_hwnd, Core::Utils::Utf8ToWide(r.ok ? "Document importé dans le dossier sécurisé AppData." : r.error).c_str(), L"GED", MB_ICONINFORMATION);
                RefreshCurrentView();
            }
        } else if (idx == 1) {
            ShellExecuteW(m_hwnd, L"open", Core::Utils::Utf8ToWide(Core::Utils::GetDocumentsDir()).c_str(), nullptr, nullptr, SW_SHOW);
        } else if (idx == 2 && selId > 0) {
            m_business.DeleteDocument(selId, user);
            RefreshCurrentView();
        } else if (idx == 3) {
            ExportCurrentTableJson("documents", "Bibliothèque documentaire");
        }
        return;
    }

    if (m_currentModule == Core::ModuleId::Users) {
        if (idx == 0) {
            std::vector<std::string> vals = {"", "", "", "SALES", ""};
            ShowSimpleFormDialog(L"Nouvel utilisateur", {L"Identifiant", L"Nom complet", L"Email", L"Rôle (ADMIN/DIRECTION/ACCOUNTING/SALES/INVENTORY/HR/VIEWER)", L"Mot de passe (6+ car.)"}, vals,
                [&](const std::vector<std::string>& v) {
                    Core::User u; u.username = v[0]; u.fullName = v[1]; u.email = v[2]; u.roleCode = v[3]; u.active = true;
                    auto r = m_db.CreateUser(u, v[4]);
                    if (!r.ok) { MessageBoxW(m_hwnd, Core::Utils::Utf8ToWide(r.error).c_str(), L"Erreur", MB_ICONERROR); return false; }
                    return true;
                });
            RefreshCurrentView();
        } else if (idx == 1 && selId > 0) {
            m_db.DeleteUser(selId);
            RefreshCurrentView();
        } else if (idx == 2) {
            FillListColumns({L"Horodatage", L"Utilisateur", L"Module", L"Action", L"Détails"}, {155, 115, 115, 160, 340});
            for (const auto& a : m_db.GetRecentActivities(50)) {
                AddListRow({a.timestamp, a.username, a.module, a.action, a.details});
            }
        } else if (idx == 3) {
            RefreshCurrentView();
        }
        return;
    }

    if (m_currentModule == Core::ModuleId::Reports) {
        if (idx == 0) ExportCurrentTablePdf("rapport_erp", "Rapport de gestion My ERP Pro");
        else if (idx == 1) ExportCurrentTableCsv("rapport_erp");
        else if (idx == 2) ExportCurrentTableJson("rapport_erp", "Rapport de gestion My ERP Pro");
        else if (idx == 3) RefreshCurrentView();
        return;
    }

    if (m_currentModule == Core::ModuleId::Settings) {
        if (idx == 0) {
            std::vector<std::string> vals = {m_settings.name, m_settings.siret, m_settings.vatNumber, m_settings.email, m_settings.accentHex};
            ShowSimpleFormDialog(L"Paramètres de l'entreprise", {L"Raison sociale", L"SIRET", L"N° TVA", L"Email", L"Couleur accent (#RRGGBB)"}, vals,
                [&](const std::vector<std::string>& v) {
                    m_settings.name = v[0]; m_settings.siret = v[1]; m_settings.vatNumber = v[2]; m_settings.email = v[3];
                    if (v[4].size() == 7 && v[4][0] == '#') m_settings.accentHex = v[4];
                    Core::Config::Save(Core::Utils::GetLocalAppDataDir() + "\\Configuration.json", m_settings);
                    m_theme = m_theme.dark ? ThemePalette::Dark(m_settings.accentHex) : ThemePalette::Light(m_settings.accentHex);
                    return true;
                });
            RefreshCurrentView();
            InvalidateRect(m_hwnd, nullptr, FALSE);
        } else if (idx == 1) {
            std::string bkp = Core::Utils::GetBackupsDir() + "\\backup_" + Core::Utils::CurrentDateISO() + ".db";
            auto r = m_db.BackupTo(bkp);
            MessageBoxW(m_hwnd, Core::Utils::Utf8ToWide(r.ok ? ("Sauvegarde SQLite créée :\n" + bkp) : r.error).c_str(),
                        L"Sauvegarde", r.ok ? MB_ICONINFORMATION : MB_ICONERROR);
        } else if (idx == 2) {
            wchar_t fileBuf[MAX_PATH]{};
            OPENFILENAMEW ofn{}; ofn.lStructSize = sizeof(ofn); ofn.hwndOwner = m_hwnd;
            ofn.lpstrFile = fileBuf; ofn.nMaxFile = MAX_PATH; ofn.Flags = OFN_FILEMUSTEXIST;
            if (GetOpenFileNameW(&ofn)) {
                auto r = m_db.RestoreFrom(Core::Utils::WideToUtf8(fileBuf));
                MessageBoxW(m_hwnd, Core::Utils::Utf8ToWide(r.ok ? "Restauration réussie." : r.error).c_str(), L"Restauration", MB_ICONINFORMATION);
                RefreshCurrentView();
            }
        } else if (idx == 3) {
            ShellExecuteW(m_hwnd, L"open", Core::Utils::Utf8ToWide(Core::Utils::GetLocalAppDataDir()).c_str(), nullptr, nullptr, SW_SHOW);
        }
    }
}

void MainWindow::PerformGlobalSearch() {
    wchar_t buf[256]{};
    GetWindowTextW(m_hSearchEdit, buf, 256);
    std::string q = Core::Utils::WideToUtf8(buf);
    if (q.empty()) return;

    auto results = m_business.GlobalSearch(q);
    m_currentModule = Core::ModuleId::Reports;
    RECT rc{}; GetClientRect(m_hwnd, &rc);
    LayoutControls(rc.right - rc.left, rc.bottom - rc.top);
    FillListColumns({L"Catégorie", L"Titre / Référence", L"Détails"}, {150, 320, 420});
    for (const auto& r : results) {
        m_lastRowIds.push_back(r.entityId);
        AddListRow({r.category, r.title, r.subtitle});
    }
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

void MainWindow::ToggleTheme() {
    if (m_theme.dark) {
        m_settings.theme = "light";
        m_theme = ThemePalette::Light(m_settings.accentHex);
        SetWindowTextW(m_hThemeBtn, L"Mode sombre");
    } else {
        m_settings.theme = "dark";
        m_theme = ThemePalette::Dark(m_settings.accentHex);
        SetWindowTextW(m_hThemeBtn, L"Mode clair");
    }
    Core::Config::Save(Core::Utils::GetLocalAppDataDir() + "\\Configuration.json", m_settings);
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

void MainWindow::PaintFrame() {
    RECT rc{}; GetClientRect(m_hwnd, &rc);
    float w = static_cast<float>(rc.right - rc.left);
    float h = static_cast<float>(rc.bottom - rc.top);

    m_d2d.BeginDraw();
    auto* rt = m_d2d.RT();
    if (!rt) return;
    rt->Clear(m_theme.appBg);

    // 1. Sidebar
    m_d2d.FillRoundRect({0, 0, kSidebarWidth, h}, 0.0f, m_theme.sidebarBg);
    m_d2d.DrawTextStr("My ERP Pro", {22, 16, kSidebarWidth - 16, 46}, m_d2d.FontTitle(), D2D1::ColorF(D2D1::ColorF::White));
    m_d2d.DrawTextStr("PGI WINDOWS NATIF", {22, 44, kSidebarWidth - 16, 62}, m_d2d.FontSmall(), D2D1::ColorF(0.60f, 0.72f, 0.88f, 1.0f));

    float ny = 78.0f;
    for (const auto& item : kNavItems) {
        bool active = (item.id == m_currentModule);
        if (active) {
            m_d2d.FillRoundRect({10, ny, kSidebarWidth - 10, ny + 38}, 7.0f, m_theme.sidebarActiveBg);
        }
        D2D1_COLOR_F tc = active ? D2D1::ColorF(D2D1::ColorF::White) : m_theme.sidebarText;
        std::string txt = std::string(item.glyph) + "  " + item.label;
        m_d2d.DrawTextStr(txt, {20, ny, kSidebarWidth - 16, ny + 38}, active ? m_d2d.FontBold() : m_d2d.FontBody(), tc);
        ny += 42.0f;
    }

    // Logged user badge at sidebar bottom
    const auto& u = m_security.CurrentUser();
    m_d2d.FillRoundRect({12, h - 62, kSidebarWidth - 12, h - 12}, 8.0f, D2D1::ColorF(1, 1, 1, 0.08f));
    m_d2d.DrawTextStr(u.fullName.empty() ? u.username : u.fullName, {24, h - 56, kSidebarWidth - 18, h - 34}, m_d2d.FontBold(), D2D1::ColorF(D2D1::ColorF::White));
    m_d2d.DrawTextStr(u.roleName, {24, h - 36, kSidebarWidth - 18, h - 16}, m_d2d.FontSmall(), D2D1::ColorF(0.70f, 0.80f, 0.94f, 1.0f));

    // 2. Top Header
    m_d2d.FillRoundRect({kSidebarWidth, 0, w, kHeaderHeight}, 0.0f, m_theme.headerBg);
    m_d2d.StrokeRoundRect({kSidebarWidth, kHeaderHeight - 1, w, kHeaderHeight}, 0.0f, m_theme.border, 1.0f);

    // 3. Content Area Title
    std::string heading = ModuleTitle(m_currentModule);
    m_d2d.DrawTextStr(heading, {kSidebarWidth + 24, kHeaderHeight + 12, w - 24, kHeaderHeight + 46}, m_d2d.FontTitle(), m_theme.textPrimary);

    if (m_currentModule == Core::ModuleId::Dashboard) {
        float left = kSidebarWidth + 24.0f;
        float right = w - 24.0f;
        float availW = std::max(400.0f, right - left);
        float gap = 16.0f;
        float cardW = (availW - gap * 3.0f) / 4.0f;
        float y1 = kHeaderHeight + 56.0f;
        float cardH = 104.0f;

        m_d2d.DrawKpiCard({left, y1, left + cardW, y1 + cardH}, "Chiffre d'affaires HT",
                          Core::Utils::FormatMoney(m_cachedStats.totalRevenue),
                          "Ce mois : " + Core::Utils::FormatMoney(m_cachedStats.monthSales), m_theme.accent, m_theme);
        m_d2d.DrawKpiCard({left + (cardW + gap), y1, left + cardW * 2 + gap, y1 + cardH}, "Trésorerie (512)",
                          Core::Utils::FormatMoney(m_cachedStats.cashBalance),
                          "Résultat : " + Core::Utils::FormatMoney(m_cachedStats.netProfit), m_theme.success, m_theme);
        m_d2d.DrawKpiCard({left + (cardW + gap) * 2, y1, left + cardW * 3 + gap * 2, y1 + cardH}, "Valeur du stock",
                          Core::Utils::FormatMoney(m_cachedStats.stockValue),
                          std::to_string(m_cachedStats.stockAlerts) + " alerte(s) stock bas", m_theme.warning, m_theme);
        m_d2d.DrawKpiCard({left + (cardW + gap) * 3, y1, right, y1 + cardH}, "Factures en attente",
                          std::to_string(m_cachedStats.pendingInvoices),
                          std::to_string(m_cachedStats.overdueInvoices) + " en retard • " + std::to_string(m_cachedStats.openOrders) + " cmd", m_theme.danger, m_theme);

        // Charts Row
        float y2 = y1 + cardH + 20.0f;
        float chartH = std::max(220.0f, std::min(310.0f, h - y2 - 200.0f));
        float leftChartW = availW * 0.62f;
        m_d2d.DrawBarChart({left, y2, left + leftChartW, y2 + chartH}, "Évolution mensuelle CA / Charges (données SQLite)", m_cachedStats.monthlySeries, m_theme);
        m_d2d.DrawExpenseChart({left + leftChartW + gap, y2, right, y2 + chartH}, "Répartition des charges", m_cachedStats.expenseBreakdown, m_theme);

        // Recent Activity Panel
        float y3 = y2 + chartH + 20.0f;
        if (y3 + 80.0f < h) {
            D2D1_RECT_F actRc{left, y3, right, h - 20.0f};
            m_d2d.FillRoundRect(actRc, 10.0f, m_theme.cardBg);
            m_d2d.StrokeRoundRect(actRc, 10.0f, m_theme.border, 1.0f);
            m_d2d.DrawTextStr("Activités récentes & Audit", {left + 18, y3 + 10, right - 18, y3 + 34}, m_d2d.FontBold(), m_theme.textPrimary);
            float ay = y3 + 40.0f;
            for (size_t i = 0; i < m_cachedStats.recentActivities.size() && ay + 24.0f < actRc.bottom; ++i) {
                const auto& a = m_cachedStats.recentActivities[i];
                std::string line = a.timestamp + "  •  [" + a.module + "] " + a.action + " — " + a.details + " (" + a.username + ")";
                m_d2d.DrawTextStr(line, {left + 18, ay, right - 18, ay + 22}, m_d2d.FontSmall(), m_theme.textSecondary);
                ay += 24.0f;
            }
        }
    }

    m_d2d.EndDraw();
}

LRESULT MainWindow::HandleMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_SIZE: {
            UINT w = LOWORD(lp), h = HIWORD(lp);
            m_d2d.Resize(w, h);
            LayoutControls(w, h);
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            BeginPaint(hwnd, &ps);
            PaintFrame();
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_ERASEBKGND:
            return 1;
        case WM_LBUTTONDOWN: {
            int x = LOWORD(lp), y = HIWORD(lp);
            if (x >= 0 && x < static_cast<int>(kSidebarWidth) && y >= 78) {
                int idx = (y - 78) / 42;
                if (idx >= 0 && idx < static_cast<int>(sizeof(kNavItems) / sizeof(kNavItems[0]))) {
                    SwitchModule(kNavItems[idx].id);
                }
            }
            return 0;
        }
        case WM_COMMAND: {
            int id = LOWORD(wp);
            if (id == IDC_SEARCH_BTN) PerformGlobalSearch();
            else if (id == IDC_THEME_BTN) ToggleTheme();
            else if (id == IDC_NOTIF_BTN) {
                auto notifs = m_db.GetNotifications(false, 10);
                std::ostringstream oss;
                for (const auto& n : notifs) oss << "[" << n.level << "] " << n.title << "\n" << n.message << "\n\n";
                if (notifs.empty()) oss << "Aucune alerte active.";
                MessageBoxW(m_hwnd, Core::Utils::Utf8ToWide(oss.str()).c_str(), L"Notifications & Alertes", MB_ICONINFORMATION);
                m_db.MarkAllNotificationsRead();
            } else if (id >= IDC_ACTION_BASE && id < IDC_ACTION_BASE + 4) {
                HandleAction(id - IDC_ACTION_BASE);
            }
            return 0;
        }
        case WM_DESTROY:
            if (m_db.IsOpen()) {
                m_db.BackupTo(Core::Utils::GetBackupsDir() + "\\auto_last_exit.db");
            }
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

} // namespace MyERP::UI
