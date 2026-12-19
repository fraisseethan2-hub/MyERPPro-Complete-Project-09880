#include <iostream>
#include <cassert>
#include <cmath>
#include <filesystem>
#include "MyERP/Core/Utils.h"
#include "MyERP/Security/SecurityManager.h"
#include "MyERP/Data/Database.h"
#include "MyERP/Inventory/InventoryService.h"
#include "MyERP/Sales/SalesService.h"
#include "MyERP/Accounting/AccountingService.h"
#include "MyERP/HR/HRService.h"
#include "MyERP/Business/BusinessService.h"
#include "MyERP/Reporting/ReportingService.h"

#define CHECK(cond, msg) do { if (!(cond)) { std::cerr << "[ECHEC] " << msg << "\n"; return 1; } else { std::cout << "[OK] " << msg << "\n"; } } while(0)

int main() {
    std::cout << "=== My ERP Pro — Suite de tests automatisés ===\n";

    // 1. Security PBKDF2-HMAC-SHA256
    std::string hash = MyERP::Security::SecurityManager::HashPassword("SecretTest#2026", 10000);
    CHECK(!hash.empty(), "Génération hash PBKDF2-HMAC-SHA256");
    CHECK(MyERP::Security::SecurityManager::VerifyPassword("SecretTest#2026", hash), "Vérification mot de passe valide");
    CHECK(!MyERP::Security::SecurityManager::VerifyPassword("MauvaisMotDePasse", hash), "Rejet mot de passe invalide");

    // 2. RBAC Permissions
    CHECK(MyERP::Security::SecurityManager::HasPermission("ADMIN", MyERP::Core::ModuleId::Users, MyERP::Core::PermissionAction::Delete), "RBAC ADMIN delete Users");
    CHECK(!MyERP::Security::SecurityManager::HasPermission("SALES", MyERP::Core::ModuleId::HR, MyERP::Core::PermissionAction::View), "RBAC SALES bloqué sur HR");
    CHECK(MyERP::Security::SecurityManager::HasPermission("ACCOUNTING", MyERP::Core::ModuleId::Accounting, MyERP::Core::PermissionAction::Validate), "RBAC ACCOUNTING valide écritures");

    // 3. HT / TVA / TTC calculations
    MyERP::Core::DocumentLine line;
    line.quantity = 3; line.unitPrice = 100.0; line.discountPercent = 10.0; line.vatRate = 20.0;
    MyERP::Sales::SalesService::CalculateLineTotals(line);
    CHECK(std::fabs(line.totalHT - 270.0) < 0.01, "Calcul HT avec remise 10%");
    CHECK(std::fabs(line.totalVAT - 54.0) < 0.01, "Calcul TVA 20%");
    CHECK(std::fabs(line.totalTTC - 324.0) < 0.01, "Calcul TTC");

    // 4. SQLite Database initialization in temp directory
    std::string testDb = "test_myerppro.db";
    std::filesystem::remove(testDb);
    MyERP::Data::Database db;
    CHECK(db.Open(testDb).ok, "Ouverture base SQLite");
    CHECK(db.InitializeSchema().ok, "Création schéma SQLite complet");
    CHECK(db.SeedDemoDataIfEmpty().ok, "Insertion données de démonstration");

    // 5. Auth default admin
    CHECK(db.AuthenticateUser("admin", "Admin@2026!").ok, "Authentification admin par défaut");
    CHECK(!db.AuthenticateUser("admin", "wrong").ok, "Refus mauvais mot de passe admin");

    // 6. Full commercial lifecycle: Customer -> Product -> Quote -> Order -> Invoice -> Validate -> Payment
    MyERP::Inventory::InventoryService inv(db);
    MyERP::Sales::SalesService sales(db, inv);
    MyERP::Accounting::AccountingService acc(db);
    MyERP::HR::HRService hr(db);
    MyERP::Business::BusinessService bus(db, inv, sales, acc);

    MyERP::Core::Customer c;
    c.companyName = "Test Corp SAS"; c.city = "Toulouse";
    auto cRes = sales.CreateCustomer(c, "admin");
    CHECK(cRes.ok, "Création client CRM");

    MyERP::Core::Product p;
    p.sku = "TEST-001"; p.name = "Serveur Test"; p.purchasePrice = 500; p.salePrice = 1000; p.quantity = 10; p.alertThreshold = 3;
    auto pRes = inv.CreateProduct(p);
    CHECK(pRes.ok, "Création produit stock");

    MyERP::Core::Quote q;
    q.customerId = cRes.value;
    q.lines.push_back({0, pRes.value, "TEST-001", "Serveur Test", 2, 1000, 0, 20, 0, 0, 0});
    auto qRes = sales.CreateQuote(q, "admin");
    CHECK(qRes.ok, "Création devis");

    auto ordRes = sales.ConvertQuoteToOrder(qRes.value, "admin");
    CHECK(ordRes.ok, "Conversion devis -> commande");

    auto invRes = sales.ConvertOrderToInvoice(ordRes.value, "admin");
    CHECK(invRes.ok, "Conversion commande -> facture");

    CHECK(sales.ValidateInvoice(invRes.value, "admin").ok, "Validation facture + sortie stock + écritures VE");
    auto pAfter = inv.GetProduct(pRes.value);
    CHECK(pAfter.ok && pAfter.value.quantity == 8, "Stock décrémenté automatiquement (10 -> 8)");

    MyERP::Core::Payment pay{0, invRes.value, "", "", 2400.0, "Virement", "VIR-TEST", ""};
    CHECK(sales.RecordPayment(pay, "admin").ok, "Enregistrement règlement intégral");

    // 7. Double-entry accounting balance check
    double deb = 0, cred = 0;
    CHECK(acc.IsJournalBalanced(deb, cred), "Équilibre Débit/Crédit du journal comptable");

    // 8. Global Search & Dashboard KPIs
    CHECK(!bus.GlobalSearch("Test Corp").empty(), "Recherche globale multi-modules");
    auto stats = bus.ComputeDashboardStats();
    CHECK(stats.totalRevenue > 0.0 && stats.customerCount >= 5, "Calcul KPI tableau de bord depuis SQLite");

    // 9. Backup / Restore
    std::string bkp = "test_myerppro_backup.db";
    CHECK(db.BackupTo(bkp).ok, "Sauvegarde SQLite en ligne");
    CHECK(std::filesystem::exists(bkp), "Fichier sauvegarde existant");

    // 10. Exports CSV / JSON / PDF
    CHECK(MyERP::Reporting::ReportingService::ExportTableCsv("test_out.csv", {"A","B"}, {{"1","2"}}).ok, "Export CSV");
    CHECK(MyERP::Reporting::ReportingService::ExportJson("test_out.json", "Test", {"A"}, {{"Val"}}).ok, "Export JSON");
    CHECK(MyERP::Reporting::ReportingService::ExportSimplePdf("test_out.pdf", "Rapport Test", {"Ligne 1", "Ligne 2"}).ok, "Export PDF");

    db.Close();
    std::filesystem::remove(testDb);
    std::filesystem::remove(bkp);
    std::filesystem::remove("test_out.csv");
    std::filesystem::remove("test_out.json");
    std::filesystem::remove("test_out.pdf");

    std::cout << "=== TOUS LES TESTS ONT REUSSI ===\n";
    return 0;
}
