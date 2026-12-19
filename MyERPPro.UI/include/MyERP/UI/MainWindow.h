#pragma once
#include "MyERP/UI/Export.h"
#include "MyERP/UI/D2DRenderer.h"
#include "MyERP/UI/Theme.h"
#include "MyERP/Core/Types.h"
#include "MyERP/Data/Database.h"
#include "MyERP/Security/SecurityManager.h"
#include "MyERP/Inventory/InventoryService.h"
#include "MyERP/Sales/SalesService.h"
#include "MyERP/Accounting/AccountingService.h"
#include "MyERP/HR/HRService.h"
#include "MyERP/Business/BusinessService.h"
#include <windows.h>
#include <string>
#include <vector>

namespace MyERP::UI {

class MYERP_UI_API MainWindow {
public:
    MainWindow(HINSTANCE hInstance,
               Data::Database& db,
               Security::SecurityManager& security,
               Inventory::InventoryService& inventory,
               Sales::SalesService& sales,
               Accounting::AccountingService& accounting,
               HR::HRService& hr,
               Business::BusinessService& business,
               Core::CompanySettings& settings);
    ~MainWindow();

    bool Create();
    int RunMessageLoop();

private:
    static LRESULT CALLBACK WndProcStatic(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT HandleMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

    void CreateControls();
    void LayoutControls(int w, int h);
    void SwitchModule(Core::ModuleId mod);
    void RefreshCurrentView();
    void PaintFrame();

    void FillListColumns(const std::vector<std::wstring>& cols, const std::vector<int>& widths);
    void AddListRow(const std::vector<std::string>& vals);
    int GetSelectedRowIndex() const;
    std::string GetSelectedFirstCell() const;

    void HandleAction(int buttonIndex);
    void PerformGlobalSearch();
    void ShowSimpleFormDialog(const std::wstring& title, const std::vector<std::wstring>& labels,
                              std::vector<std::string>& values, std::function<bool(const std::vector<std::string>&)> onSubmit);
    void ExportCurrentTableCsv(const std::string& defaultName);
    void ExportCurrentTablePdf(const std::string& defaultName, const std::string& title);
    void ExportCurrentTableJson(const std::string& defaultName, const std::string& title);
    void ToggleTheme();

    HINSTANCE m_hInstance = nullptr;
    HWND m_hwnd = nullptr;
    HWND m_hList = nullptr;
    HWND m_hSearchEdit = nullptr;
    HWND m_hSearchBtn = nullptr;
    HWND m_hThemeBtn = nullptr;
    HWND m_hNotifBtn = nullptr;
    HWND m_hActionBtns[4]{};
    HFONT m_hFontUI = nullptr;

    D2DRenderer m_d2d;
    ThemePalette m_theme;
    Core::ModuleId m_currentModule = Core::ModuleId::Dashboard;
    Core::DashboardStats m_cachedStats;

    std::vector<std::string> m_lastHeaders;
    std::vector<std::vector<std::string>> m_lastRows;
    std::vector<int64_t> m_lastRowIds;

    Data::Database& m_db;
    Security::SecurityManager& m_security;
    Inventory::InventoryService& m_inventory;
    Sales::SalesService& m_sales;
    Accounting::AccountingService& m_accounting;
    HR::HRService& m_hr;
    Business::BusinessService& m_business;
    Core::CompanySettings& m_settings;

    static constexpr float kSidebarWidth = 232.0f;
    static constexpr float kHeaderHeight = 62.0f;
};

} // namespace MyERP::UI
