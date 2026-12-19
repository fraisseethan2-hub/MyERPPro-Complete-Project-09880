#include <windows.h>
#include <commctrl.h>
#include "MyERP/Core/Utils.h"
#include "MyERP/Core/Config.h"
#include "MyERP/Security/SecurityManager.h"
#include "MyERP/Data/Database.h"
#include "MyERP/Inventory/InventoryService.h"
#include "MyERP/Sales/SalesService.h"
#include "MyERP/Accounting/AccountingService.h"
#include "MyERP/HR/HRService.h"
#include "MyERP/Business/BusinessService.h"
#include "MyERP/UI/LoginDialog.h"
#include "MyERP/UI/MainWindow.h"

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int) {
    // Enable Per-Monitor DPI v2
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    // Initialize Common Controls v6
    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&icc);

    // Single-instance mutex
    HANDLE hMutex = CreateMutexW(nullptr, TRUE, L"Global\\MyERPPro_SingleInstance_Mutex");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        MessageBoxW(nullptr, L"My ERP Pro est déjà en cours d'exécution.", L"My ERP Pro", MB_ICONINFORMATION);
        return 0;
    }

    auto settings = MyERP::Core::Config::Load(MyERP::Core::Config::DefaultConfigPath());
    MyERP::Core::Utils::LogInfo("Démarrage My ERP Pro v1.0.0");

    MyERP::Data::Database db;
    auto openRes = db.Open(MyERP::Core::Utils::GetDatabasePath());
    if (!openRes.ok) {
        MessageBoxW(nullptr, MyERP::Core::Utils::Utf8ToWide("Erreur base de données : " + openRes.error).c_str(),
                    L"My ERP Pro", MB_ICONERROR);
        return 1;
    }
    db.InitializeSchema();
    db.SeedDemoDataIfEmpty();

    MyERP::Security::SecurityManager security;
    if (!MyERP::UI::LoginDialog::Show(hInstance, db, security)) {
        CloseHandle(hMutex);
        return 0;
    }

    MyERP::Inventory::InventoryService inventory(db);
    MyERP::Sales::SalesService sales(db, inventory);
    MyERP::Accounting::AccountingService accounting(db);
    MyERP::HR::HRService hr(db);
    MyERP::Business::BusinessService business(db, inventory, sales, accounting);

    MyERP::UI::MainWindow mainWin(hInstance, db, security, inventory, sales, accounting, hr, business, settings);
    if (!mainWin.Create()) {
        MessageBoxW(nullptr, L"Impossible d'initialiser la fenêtre principale.", L"My ERP Pro", MB_ICONERROR);
        CloseHandle(hMutex);
        return 1;
    }

    int code = mainWin.RunMessageLoop();
    CloseHandle(hMutex);
    return code;
}
