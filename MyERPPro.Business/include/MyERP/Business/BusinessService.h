#pragma once
#include "MyERP/Business/Export.h"
#include "MyERP/Core/Types.h"
#include "MyERP/Data/Database.h"
#include "MyERP/Inventory/InventoryService.h"
#include "MyERP/Sales/SalesService.h"
#include "MyERP/Accounting/AccountingService.h"
#include <vector>
#include <string>

namespace MyERP::Business {

class MYERP_BUSINESS_API BusinessService {
public:
    BusinessService(Data::Database& db, Inventory::InventoryService& inv,
                    Sales::SalesService& sales, Accounting::AccountingService& acc);

    // Suppliers
    std::vector<Core::Supplier> ListSuppliers(const std::string& filter = "");
    Core::Result<int64_t> CreateSupplier(const Core::Supplier& s, const std::string& username);
    Core::VoidResult DeleteSupplier(int64_t id, const std::string& username);

    // Purchase Orders & Reception (auto stock entry)
    std::vector<Core::PurchaseOrder> ListPurchaseOrders();
    Core::Result<int64_t> CreatePurchaseOrder(Core::PurchaseOrder& po, const std::string& username);
    Core::VoidResult ReceivePurchaseOrder(int64_t poId, const std::string& username);

    // Projects & Tasks
    std::vector<Core::Project> ListProjects();
    Core::Result<int64_t> CreateProject(const Core::Project& p, const std::string& username);
    std::vector<Core::ProjectTask> ListTasks(int64_t projectId = 0);
    Core::Result<int64_t> CreateTask(const Core::ProjectTask& t, const std::string& username);
    Core::VoidResult UpdateTaskStatus(int64_t taskId, const std::string& status, const std::string& username);

    // Document Management (copies into %LOCALAPPDATA%\MyERPPro\Documents)
    std::vector<Core::DocumentRecord> ListDocuments(const std::string& categoryFilter = "");
    Core::Result<int64_t> ImportDocument(const std::string& sourceFilePath, const std::string& title,
                                         const std::string& category, const std::string& linkedType,
                                         int64_t linkedId, const std::string& username);
    Core::VoidResult DeleteDocument(int64_t docId, const std::string& username);

    // Global Search across 9 categories
    std::vector<Core::GlobalSearchResult> GlobalSearch(const std::string& query);

    // Real-time Dashboard KPIs from SQLite
    Core::DashboardStats ComputeDashboardStats();

private:
    Data::Database& m_db;
    Inventory::InventoryService& m_inventory;
    Sales::SalesService& m_sales;
    Accounting::AccountingService& m_accounting;
};

} // namespace MyERP::Business
