#pragma once
#include "MyERP/Sales/Export.h"
#include "MyERP/Core/Types.h"
#include "MyERP/Data/Database.h"
#include "MyERP/Inventory/InventoryService.h"
#include <vector>
#include <string>

namespace MyERP::Sales {

class MYERP_SALES_API SalesService {
public:
    SalesService(Data::Database& db, Inventory::InventoryService& inventory);

    // Pure math helper for HT / TVA / TTC
    static void CalculateLineTotals(Core::DocumentLine& line);
    static void CalculateDocumentTotals(const std::vector<Core::DocumentLine>& lines,
                                        double& outHT, double& outVAT, double& outTTC);

    // Customers (CRM)
    std::vector<Core::Customer> ListCustomers(const std::string& filter = "");
    Core::Result<Core::Customer> GetCustomer(int64_t id);
    Core::Result<int64_t> CreateCustomer(const Core::Customer& c, const std::string& username);
    Core::VoidResult UpdateCustomer(const Core::Customer& c, const std::string& username);
    Core::VoidResult DeleteCustomer(int64_t id, const std::string& username);

    std::vector<Core::CustomerInteraction> ListInteractions(int64_t customerId);
    Core::Result<int64_t> AddInteraction(const Core::CustomerInteraction& i);

    // Quotes (Devis)
    std::vector<Core::Quote> ListQuotes(const std::string& statusFilter = "");
    Core::Result<int64_t> CreateQuote(Core::Quote& q, const std::string& username);
    Core::Result<int64_t> ConvertQuoteToOrder(int64_t quoteId, const std::string& username);

    // Orders (Commandes)
    std::vector<Core::SalesOrder> ListOrders(const std::string& statusFilter = "");
    Core::Result<int64_t> CreateOrder(Core::SalesOrder& o, const std::string& username);
    Core::VoidResult UpdateOrderStatus(int64_t orderId, const std::string& status, const std::string& username);
    Core::Result<int64_t> ConvertOrderToInvoice(int64_t orderId, const std::string& username);

    // Invoices & Credit Notes (Factures & Avoirs)
    std::vector<Core::Invoice> ListInvoices(const std::string& statusFilter = "");
    Core::Result<Core::Invoice> GetInvoice(int64_t id);
    Core::Result<int64_t> CreateInvoice(Core::Invoice& inv, const std::string& username);
    Core::VoidResult ValidateInvoice(int64_t invoiceId, const std::string& username);
    Core::Result<int64_t> CreateCreditNote(int64_t sourceInvoiceId, const std::string& reason, const std::string& username);

    // Payments (Règlements)
    std::vector<Core::Payment> ListPayments(int64_t invoiceId = 0);
    Core::Result<int64_t> RecordPayment(const Core::Payment& p, const std::string& username);

private:
    Data::Database& m_db;
    Inventory::InventoryService& m_inventory;
};

} // namespace MyERP::Sales
