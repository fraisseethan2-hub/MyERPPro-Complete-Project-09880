#pragma once
#include <string>
#include <vector>
#include <cstdint>

namespace MyERP::Core {

enum class ModuleId : int {
    Dashboard = 0,
    Customers,
    Sales,
    Invoicing,
    Purchases,
    Inventory,
    Accounting,
    HR,
    Projects,
    Documents,
    Users,
    Reports,
    Settings
};

enum class PermissionAction : int {
    View = 1,
    Create = 2,
    Edit = 4,
    Delete = 8,
    Export = 16,
    Validate = 32,
    All = 63
};

template<typename T>
struct Result {
    bool ok = false;
    T value{};
    std::string error;

    static Result<T> Success(T v) { return Result<T>{true, std::move(v), {}}; }
    static Result<T> Failure(std::string err) { return Result<T>{false, T{}, std::move(err)}; }
};

struct VoidResult {
    bool ok = false;
    std::string error;

    static VoidResult Success() { return VoidResult{true, {}}; }
    static VoidResult Failure(std::string err) { return VoidResult{false, std::move(err)}; }
};

struct Role {
    int64_t id = 0;
    std::string code;        // ADMIN, DIRECTION, ACCOUNTING, SALES, INVENTORY, HR, VIEWER
    std::string name;        // Nom français
    std::string description;
};

struct User {
    int64_t id = 0;
    std::string username;
    std::string fullName;
    std::string email;
    std::string passwordHash; // format: pbkdf2$iterations$saltHex$hashHex
    int64_t roleId = 0;
    std::string roleCode;
    std::string roleName;
    bool active = true;
    std::string lastLogin;
    std::string createdAt;
};

struct Customer {
    int64_t id = 0;
    std::string code;
    std::string companyName;
    std::string contactName;
    std::string category;     // Prospect, Client, VIP, Partenaire
    std::string email;
    std::string phone;
    std::string address;
    std::string postalCode;
    std::string city;
    std::string country = "France";
    std::string siret;
    std::string vatNumber;
    std::string notes;
    std::string createdAt;
};

struct CustomerInteraction {
    int64_t id = 0;
    int64_t customerId = 0;
    std::string type;        // Appel, Email, Réunion, Note
    std::string subject;
    std::string summary;
    std::string date;
    std::string author;
};

struct Supplier {
    int64_t id = 0;
    std::string code;
    std::string companyName;
    std::string contactName;
    std::string email;
    std::string phone;
    std::string address;
    std::string postalCode;
    std::string city;
    std::string country = "France";
    std::string siret;
    std::string paymentTerms = "30 jours fin de mois";
    std::string notes;
    std::string createdAt;
};

struct Category {
    int64_t id = 0;
    std::string name;
    std::string description;
};

struct Product {
    int64_t id = 0;
    std::string sku;
    std::string name;
    std::string description;
    int64_t categoryId = 0;
    std::string categoryName;
    double purchasePrice = 0.0;
    double salePrice = 0.0;
    double vatRate = 20.0;
    int quantity = 0;
    int minStock = 5;
    int maxStock = 500;
    int alertThreshold = 10;
    std::string unit = "Unité";
    bool active = true;
};

struct StockMovement {
    int64_t id = 0;
    int64_t productId = 0;
    std::string productSku;
    std::string productName;
    std::string type;        // ENTREE, SORTIE, AJUSTEMENT, TRANSFERT, INVENTAIRE
    int quantityDelta = 0;
    int quantityAfter = 0;
    std::string reference;   // ex: FAC-2026-0001, ACH-2026-0002
    std::string reason;
    std::string createdAt;
    std::string createdBy;
};

struct DocumentLine {
    int64_t id = 0;
    int64_t productId = 0;
    std::string productSku;
    std::string description;
    double quantity = 1.0;
    double unitPrice = 0.0;
    double discountPercent = 0.0;
    double vatRate = 20.0;
    double totalHT = 0.0;
    double totalVAT = 0.0;
    double totalTTC = 0.0;
};

struct Quote {
    int64_t id = 0;
    std::string number;
    int64_t customerId = 0;
    std::string customerName;
    std::string issueDate;
    std::string validUntil;
    std::string status = "Brouillon"; // Brouillon, Envoyé, Validé, Refusé, Converti
    double totalHT = 0.0;
    double totalVAT = 0.0;
    double totalTTC = 0.0;
    std::string notes;
    std::vector<DocumentLine> lines;
};

struct SalesOrder {
    int64_t id = 0;
    std::string number;
    int64_t customerId = 0;
    std::string customerName;
    int64_t quoteId = 0;
    std::string orderDate;
    std::string deliveryDate;
    std::string status = "En cours"; // En cours, Préparée, Livrée, Facturée, Annulée
    double totalHT = 0.0;
    double totalVAT = 0.0;
    double totalTTC = 0.0;
    std::string notes;
    std::vector<DocumentLine> lines;
};

struct Invoice {
    int64_t id = 0;
    std::string number;
    std::string docType = "FACTURE"; // FACTURE, AVOIR
    int64_t customerId = 0;
    std::string customerName;
    int64_t orderId = 0;
    std::string issueDate;
    std::string dueDate;
    std::string status = "Brouillon"; // Brouillon, Validée, Partiellement payée, Payée, En retard, Annulée
    std::string paymentTerms = "30 jours";
    double totalHT = 0.0;
    double totalVAT = 0.0;
    double totalTTC = 0.0;
    double amountPaid = 0.0;
    std::string notes;
    std::string eInvoiceStatus = "Non transmis (Factur-X ready)";
    std::vector<DocumentLine> lines;
};

struct Payment {
    int64_t id = 0;
    int64_t invoiceId = 0;
    std::string invoiceNumber;
    std::string paymentDate;
    double amount = 0.0;
    std::string method = "Virement"; // Virement, CB, Chèque, Espèces, Prélèvement
    std::string reference;
    std::string notes;
};

struct PurchaseOrder {
    int64_t id = 0;
    std::string number;
    int64_t supplierId = 0;
    std::string supplierName;
    std::string orderDate;
    std::string expectedDate;
    std::string status = "Commandée"; // Demande, Commandée, Reçue, Facturée, Annulée
    double totalHT = 0.0;
    double totalVAT = 0.0;
    double totalTTC = 0.0;
    std::string notes;
    std::vector<DocumentLine> lines;
};

struct AccountingAccount {
    std::string code;   // ex: 411000, 401000, 706000, 512000
    std::string label;
    std::string accountClass; // Actif, Passif, Charges, Produits, Trésorerie
};

struct AccountingEntry {
    int64_t id = 0;
    std::string entryDate;
    std::string journalCode; // VE (Ventes), AC (Achats), BQ (Banque), OD (Opérations diverses)
    std::string accountCode;
    std::string accountLabel;
    std::string reference;
    std::string label;
    double debit = 0.0;
    double credit = 0.0;
    bool reconciled = false;
    bool validated = true;
};

struct TrialBalanceRow {
    std::string accountCode;
    std::string accountLabel;
    double totalDebit = 0.0;
    double totalCredit = 0.0;
    double balanceDebit = 0.0;
    double balanceCredit = 0.0;
};

struct FinancialSummary {
    double totalRevenue = 0.0;      // Produits (classe 7)
    double totalExpenses = 0.0;     // Charges (classe 6)
    double netResult = 0.0;         // Résultat indicatif
    double totalAssets = 0.0;       // Actif (clients + stock + banque)
    double totalLiabilities = 0.0;  // Passif (fournisseurs + TVA collectée)
    double cashBalance = 0.0;       // Trésorerie (512)
    double receivables = 0.0;       // Créances clients
    double payables = 0.0;          // Dettes fournisseurs
};

struct Employee {
    int64_t id = 0;
    std::string employeeCode;
    std::string firstName;
    std::string lastName;
    std::string email;
    std::string phone;
    std::string department;
    std::string position;
    std::string contractType; // CDI, CDD, Stage, Alternance, Freelance
    std::string hireDate;
    std::string status = "Actif"; // Actif, Congé, Inactif
    double indicativeSalary = 0.0;
    std::string notes;
};

struct LeaveRequest {
    int64_t id = 0;
    int64_t employeeId = 0;
    std::string employeeName;
    std::string leaveType; // Congé payé, RTT, Maladie, Sans solde
    std::string startDate;
    std::string endDate;
    std::string status = "En attente"; // En attente, Approuvé, Refusé
    std::string comment;
};

struct Project {
    int64_t id = 0;
    std::string code;
    std::string name;
    std::string description;
    std::string managerName;
    std::string startDate;
    std::string endDate;
    double budget = 0.0;
    std::string status = "En cours"; // Planifié, En cours, En pause, Terminé
    int progressPercent = 0;
};

struct ProjectTask {
    int64_t id = 0;
    int64_t projectId = 0;
    std::string projectName;
    std::string title;
    std::string description;
    std::string assignee;
    std::string priority = "Normale"; // Basse, Normale, Haute, Critique
    std::string status = "À faire";   // À faire, En cours, Revue, Terminé
    std::string dueDate;
    int progressPercent = 0;
};

struct DocumentRecord {
    int64_t id = 0;
    std::string title;
    std::string category;   // Contrat, Facture, Devis, RH, Technique, Autre
    std::string originalName;
    std::string storedPath;
    std::string linkedEntityType; // Customer, Supplier, Order, Invoice, Project, Employee
    int64_t linkedEntityId = 0;
    int64_t sizeBytes = 0;
    std::string uploadedAt;
    std::string uploadedBy;
};

struct NotificationItem {
    int64_t id = 0;
    std::string level;   // INFO, WARNING, CRITICAL
    std::string title;
    std::string message;
    bool isRead = false;
    std::string createdAt;
};

struct ActivityLog {
    int64_t id = 0;
    std::string timestamp;
    std::string username;
    std::string module;
    std::string action;
    std::string details;
};

struct MonthlyMetric {
    std::string monthLabel; // "Jan", "Fév", ...
    double revenue = 0.0;
    double expenses = 0.0;
    int orderCount = 0;
};

struct CategoryAmount {
    std::string label;
    double amount = 0.0;
};

struct DashboardStats {
    double totalRevenue = 0.0;
    double monthSales = 0.0;
    int openOrders = 0;
    int pendingInvoices = 0;
    int overdueInvoices = 0;
    int customerCount = 0;
    int supplierCount = 0;
    double stockValue = 0.0;
    int stockAlerts = 0;
    double totalExpenses = 0.0;
    double netProfit = 0.0;
    double cashBalance = 0.0;
    std::vector<MonthlyMetric> monthlySeries;
    std::vector<CategoryAmount> expenseBreakdown;
    std::vector<ActivityLog> recentActivities;
};

struct GlobalSearchResult {
    std::string category; // Client, Fournisseur, Produit, Devis, Commande, Facture, Salarié, Projet, Document
    int64_t entityId = 0;
    std::string title;
    std::string subtitle;
    ModuleId targetModule = ModuleId::Dashboard;
};

struct CompanySettings {
    std::string name = "Ma Société SAS";
    std::string legalForm = "SAS";
    std::string siret = "000 000 000 00000";
    std::string vatNumber = "FR00000000000";
    std::string address = "12 Rue de la République";
    std::string postalCode = "75001";
    std::string city = "Paris";
    std::string country = "France";
    std::string phone = "+33 1 00 00 00 00";
    std::string email = "contact@masociete.fr";
    std::string website = "https://www.masociete.fr";
    std::string currency = "EUR";
    std::string currencySymbol = "€";
    double defaultVatRate = 20.0;
    int paymentTermsDays = 30;
    std::string theme = "light"; // light | dark
    std::string accentHex = "#0F4C9C";
    std::string quotePrefix = "DEV";
    std::string orderPrefix = "CMD";
    std::string invoicePrefix = "FAC";
    std::string creditNotePrefix = "AVR";
    std::string purchasePrefix = "ACH";
};

} // namespace MyERP::Core
