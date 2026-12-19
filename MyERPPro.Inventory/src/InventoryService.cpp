#include "MyERP/Inventory/InventoryService.h"
#include "MyERP/Core/Utils.h"

namespace MyERP::Inventory {

InventoryService::InventoryService(Data::Database& db) : m_db(db) {}

std::vector<Core::Category> InventoryService::ListCategories() {
    std::vector<Core::Category> out;
    Data::Statement st(m_db.Raw(), "SELECT id, name, description FROM Categories ORDER BY name;");
    while (st.Step()) {
        out.push_back({st.ColInt64(0), st.ColText(1), st.ColText(2)});
    }
    return out;
}

Core::Result<int64_t> InventoryService::AddCategory(const std::string& name, const std::string& description) {
    Data::Statement st(m_db.Raw(), "INSERT INTO Categories(name, description) VALUES(?, ?);");
    st.BindText(1, name);
    st.BindText(2, description);
    if (!st.ExecDone()) return Core::Result<int64_t>::Failure(m_db.LastError());
    return Core::Result<int64_t>::Success(m_db.LastInsertRowId());
}

std::vector<Core::Product> InventoryService::ListProducts(const std::string& filter, bool alertsOnly) {
    std::vector<Core::Product> out;
    std::string sql =
        "SELECT p.id, p.sku, p.name, p.description, COALESCE(p.category_id,0), COALESCE(c.name,''), "
        "p.purchase_price, p.sale_price, p.vat_rate, p.quantity, p.min_stock, p.max_stock, p.alert_threshold, p.unit, p.active "
        "FROM Products p LEFT JOIN Categories c ON c.id = p.category_id WHERE 1=1 ";
    if (!filter.empty()) sql += "AND (LOWER(p.sku) LIKE ? OR LOWER(p.name) LIKE ? OR LOWER(COALESCE(c.name,'')) LIKE ?) ";
    if (alertsOnly) sql += "AND p.quantity <= p.alert_threshold ";
    sql += "ORDER BY p.name;";

    Data::Statement st(m_db.Raw(), sql);
    if (!filter.empty()) {
        std::string pat = "%" + Core::Utils::ToLowerUtf8(filter) + "%";
        st.BindText(1, pat); st.BindText(2, pat); st.BindText(3, pat);
    }
    while (st.Step()) {
        Core::Product p;
        p.id = st.ColInt64(0); p.sku = st.ColText(1); p.name = st.ColText(2);
        p.description = st.ColText(3); p.categoryId = st.ColInt64(4); p.categoryName = st.ColText(5);
        p.purchasePrice = st.ColDouble(6); p.salePrice = st.ColDouble(7); p.vatRate = st.ColDouble(8);
        p.quantity = st.ColInt(9); p.minStock = st.ColInt(10); p.maxStock = st.ColInt(11);
        p.alertThreshold = st.ColInt(12); p.unit = st.ColText(13); p.active = st.ColInt(14) != 0;
        out.push_back(std::move(p));
    }
    return out;
}

Core::Result<Core::Product> InventoryService::GetProduct(int64_t id) {
    Data::Statement st(m_db.Raw(),
        "SELECT p.id, p.sku, p.name, p.description, COALESCE(p.category_id,0), COALESCE(c.name,''), "
        "p.purchase_price, p.sale_price, p.vat_rate, p.quantity, p.min_stock, p.max_stock, p.alert_threshold, p.unit, p.active "
        "FROM Products p LEFT JOIN Categories c ON c.id = p.category_id WHERE p.id = ?;");
    st.BindInt64(1, id);
    if (!st.Step()) return Core::Result<Core::Product>::Failure("Article introuvable");
    Core::Product p;
    p.id = st.ColInt64(0); p.sku = st.ColText(1); p.name = st.ColText(2);
    p.description = st.ColText(3); p.categoryId = st.ColInt64(4); p.categoryName = st.ColText(5);
    p.purchasePrice = st.ColDouble(6); p.salePrice = st.ColDouble(7); p.vatRate = st.ColDouble(8);
    p.quantity = st.ColInt(9); p.minStock = st.ColInt(10); p.maxStock = st.ColInt(11);
    p.alertThreshold = st.ColInt(12); p.unit = st.ColText(13); p.active = st.ColInt(14) != 0;
    return Core::Result<Core::Product>::Success(std::move(p));
}

Core::Result<int64_t> InventoryService::CreateProduct(const Core::Product& p) {
    if (p.sku.empty() || p.name.empty()) return Core::Result<int64_t>::Failure("Référence et nom obligatoires.");
    Data::Statement st(m_db.Raw(),
        "INSERT INTO Products(sku, name, description, category_id, purchase_price, sale_price, vat_rate, quantity, min_stock, max_stock, alert_threshold, unit, active) "
        "VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?);");
    st.BindText(1, p.sku); st.BindText(2, p.name); st.BindText(3, p.description);
    if (p.categoryId > 0) st.BindInt64(4, p.categoryId); else st.BindNull(4);
    st.BindDouble(5, p.purchasePrice); st.BindDouble(6, p.salePrice); st.BindDouble(7, p.vatRate);
    st.BindInt(8, p.quantity); st.BindInt(9, p.minStock); st.BindInt(10, p.maxStock);
    st.BindInt(11, p.alertThreshold); st.BindText(12, p.unit.empty() ? "Unité" : p.unit);
    st.BindInt(13, p.active ? 1 : 0);
    if (!st.ExecDone()) return Core::Result<int64_t>::Failure(m_db.LastError());
    return Core::Result<int64_t>::Success(m_db.LastInsertRowId());
}

Core::VoidResult InventoryService::UpdateProduct(const Core::Product& p) {
    Data::Statement st(m_db.Raw(),
        "UPDATE Products SET sku=?, name=?, description=?, category_id=?, purchase_price=?, sale_price=?, vat_rate=?, "
        "quantity=?, min_stock=?, max_stock=?, alert_threshold=?, unit=?, active=? WHERE id=?;");
    st.BindText(1, p.sku); st.BindText(2, p.name); st.BindText(3, p.description);
    if (p.categoryId > 0) st.BindInt64(4, p.categoryId); else st.BindNull(4);
    st.BindDouble(5, p.purchasePrice); st.BindDouble(6, p.salePrice); st.BindDouble(7, p.vatRate);
    st.BindInt(8, p.quantity); st.BindInt(9, p.minStock); st.BindInt(10, p.maxStock);
    st.BindInt(11, p.alertThreshold); st.BindText(12, p.unit); st.BindInt(13, p.active ? 1 : 0);
    st.BindInt64(14, p.id);
    if (!st.ExecDone()) return Core::VoidResult::Failure(m_db.LastError());
    return Core::VoidResult::Success();
}

Core::VoidResult InventoryService::DeleteProduct(int64_t id) {
    Data::Statement st(m_db.Raw(), "DELETE FROM Products WHERE id=?;");
    st.BindInt64(1, id);
    if (!st.ExecDone()) return Core::VoidResult::Failure(m_db.LastError());
    return Core::VoidResult::Success();
}

Core::VoidResult InventoryService::RecordMovement(int64_t productId, const std::string& type, int quantityDelta,
                                                  const std::string& reference, const std::string& reason,
                                                  const std::string& username) {
    auto pr = GetProduct(productId);
    if (!pr.ok) return Core::VoidResult::Failure(pr.error);

    int newQty = pr.value.quantity + quantityDelta;
    if (newQty < 0) return Core::VoidResult::Failure("Stock insuffisant pour cette sortie.");

    Data::Transaction tx(m_db);
    {
        Data::Statement upd(m_db.Raw(), "UPDATE Products SET quantity = ? WHERE id = ?;");
        upd.BindInt(1, newQty); upd.BindInt64(2, productId);
        if (!upd.ExecDone()) return Core::VoidResult::Failure(m_db.LastError());
    }
    {
        Data::Statement ins(m_db.Raw(),
            "INSERT INTO StockMovements(product_id, type, quantity_delta, quantity_after, reference, reason, created_at, created_by) "
            "VALUES(?,?,?,?,?,?,?,?);");
        ins.BindInt64(1, productId); ins.BindText(2, type);
        ins.BindInt(3, quantityDelta); ins.BindInt(4, newQty);
        ins.BindText(5, reference); ins.BindText(6, reason);
        ins.BindText(7, Core::Utils::CurrentDateTimeISO());
        ins.BindText(8, username.empty() ? "système" : username);
        if (!ins.ExecDone()) return Core::VoidResult::Failure(m_db.LastError());
    }
    if (newQty <= pr.value.alertThreshold) {
        m_db.PushNotification("WARNING", "Alerte stock bas : " + pr.value.sku,
            pr.value.name + " est à " + std::to_string(newQty) + " unités (seuil : " + std::to_string(pr.value.alertThreshold) + ").");
    }
    m_db.LogActivity(username, "Stocks", type, pr.value.sku + " (" + std::to_string(quantityDelta) + ") -> " + std::to_string(newQty));
    tx.Commit();
    return Core::VoidResult::Success();
}

std::vector<Core::StockMovement> InventoryService::ListMovements(int limit) {
    std::vector<Core::StockMovement> out;
    Data::Statement st(m_db.Raw(),
        "SELECT m.id, m.product_id, p.sku, p.name, m.type, m.quantity_delta, m.quantity_after, m.reference, m.reason, m.created_at, m.created_by "
        "FROM StockMovements m JOIN Products p ON p.id = m.product_id ORDER BY m.id DESC LIMIT ?;");
    st.BindInt(1, limit);
    while (st.Step()) {
        Core::StockMovement m;
        m.id = st.ColInt64(0); m.productId = st.ColInt64(1); m.productSku = st.ColText(2);
        m.productName = st.ColText(3); m.type = st.ColText(4); m.quantityDelta = st.ColInt(5);
        m.quantityAfter = st.ColInt(6); m.reference = st.ColText(7); m.reason = st.ColText(8);
        m.createdAt = st.ColText(9); m.createdBy = st.ColText(10);
        out.push_back(std::move(m));
    }
    return out;
}

double InventoryService::TotalStockValuation() const {
    Data::Statement st(m_db.Raw(), "SELECT COALESCE(SUM(quantity * purchase_price), 0) FROM Products WHERE active = 1;");
    return st.Step() ? st.ColDouble(0) : 0.0;
}

int InventoryService::CountLowStockAlerts() const {
    Data::Statement st(m_db.Raw(), "SELECT COUNT(*) FROM Products WHERE active = 1 AND quantity <= alert_threshold;");
    return st.Step() ? st.ColInt(0) : 0;
}

} // namespace MyERP::Inventory
