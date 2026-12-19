#pragma once
#include "MyERP/Inventory/Export.h"
#include "MyERP/Core/Types.h"
#include "MyERP/Data/Database.h"
#include <vector>
#include <string>

namespace MyERP::Inventory {

class MYERP_INVENTORY_API InventoryService {
public:
    explicit InventoryService(Data::Database& db);

    std::vector<Core::Category> ListCategories();
    Core::Result<int64_t> AddCategory(const std::string& name, const std::string& description);

    std::vector<Core::Product> ListProducts(const std::string& filter = "", bool alertsOnly = false);
    Core::Result<Core::Product> GetProduct(int64_t id);
    Core::Result<int64_t> CreateProduct(const Core::Product& p);
    Core::VoidResult UpdateProduct(const Core::Product& p);
    Core::VoidResult DeleteProduct(int64_t id);

    // ENTREE, SORTIE, AJUSTEMENT, TRANSFERT, INVENTAIRE
    Core::VoidResult RecordMovement(int64_t productId, const std::string& type, int quantityDelta,
                                    const std::string& reference, const std::string& reason,
                                    const std::string& username);
    std::vector<Core::StockMovement> ListMovements(int limit = 100);

    double TotalStockValuation() const;
    int CountLowStockAlerts() const;

private:
    Data::Database& m_db;
};

} // namespace MyERP::Inventory
