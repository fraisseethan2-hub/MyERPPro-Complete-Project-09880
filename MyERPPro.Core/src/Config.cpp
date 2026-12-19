#include "MyERP/Core/Config.h"
#include "MyERP/Core/Utils.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <filesystem>

using json = nlohmann::json;

namespace MyERP::Core {

std::string Config::DefaultConfigPath() {
    std::string userCfg = Utils::GetLocalAppDataDir() + "\\Configuration.json";
    if (std::filesystem::exists(Utils::Utf8ToWide(userCfg))) return userCfg;
    return Utils::GetExecutableDir() + "\\Configuration.json";
}

CompanySettings Config::Load(const std::string& jsonPath) {
    CompanySettings s;
    try {
        std::ifstream f(Utils::Utf8ToWide(jsonPath));
        if (!f.is_open()) return s;
        json j;
        f >> j;
        if (j.contains("company")) {
            auto& c = j["company"];
            s.name = c.value("name", s.name);
            s.legalForm = c.value("legalForm", s.legalForm);
            s.siret = c.value("siret", s.siret);
            s.vatNumber = c.value("vatNumber", s.vatNumber);
            s.address = c.value("address", s.address);
            s.postalCode = c.value("postalCode", s.postalCode);
            s.city = c.value("city", s.city);
            s.country = c.value("country", s.country);
            s.phone = c.value("phone", s.phone);
            s.email = c.value("email", s.email);
            s.website = c.value("website", s.website);
        }
        if (j.contains("finance")) {
            auto& fin = j["finance"];
            s.currency = fin.value("currency", s.currency);
            s.currencySymbol = fin.value("currencySymbol", s.currencySymbol);
            s.defaultVatRate = fin.value("defaultVatRate", s.defaultVatRate);
            s.paymentTermsDays = fin.value("paymentTermsDays", s.paymentTermsDays);
            if (fin.contains("numbering")) {
                auto& n = fin["numbering"];
                s.quotePrefix = n.value("quotePrefix", s.quotePrefix);
                s.orderPrefix = n.value("orderPrefix", s.orderPrefix);
                s.invoicePrefix = n.value("invoicePrefix", s.invoicePrefix);
                s.creditNotePrefix = n.value("creditNotePrefix", s.creditNotePrefix);
                s.purchasePrefix = n.value("purchaseOrderPrefix", s.purchasePrefix);
            }
        }
        if (j.contains("ui")) {
            auto& u = j["ui"];
            s.theme = u.value("theme", s.theme);
            s.accentHex = u.value("accentColor", s.accentHex);
        }
    } catch (const std::exception& e) {
        Utils::LogError(std::string("Config::Load erreur: ") + e.what());
    }
    return s;
}

bool Config::Save(const std::string& jsonPath, const CompanySettings& s) {
    try {
        json j;
        {
            std::ifstream f(Utils::Utf8ToWide(jsonPath));
            if (f.is_open()) f >> j;
        }
        j["company"] = {
            {"name", s.name}, {"legalForm", s.legalForm}, {"siret", s.siret},
            {"vatNumber", s.vatNumber}, {"address", s.address}, {"postalCode", s.postalCode},
            {"city", s.city}, {"country", s.country}, {"phone", s.phone},
            {"email", s.email}, {"website", s.website}
        };
        j["finance"]["currency"] = s.currency;
        j["finance"]["currencySymbol"] = s.currencySymbol;
        j["finance"]["defaultVatRate"] = s.defaultVatRate;
        j["finance"]["paymentTermsDays"] = s.paymentTermsDays;
        j["finance"]["numbering"] = {
            {"quotePrefix", s.quotePrefix},
            {"orderPrefix", s.orderPrefix},
            {"invoicePrefix", s.invoicePrefix},
            {"creditNotePrefix", s.creditNotePrefix},
            {"purchaseOrderPrefix", s.purchasePrefix}
        };
        j["ui"]["theme"] = s.theme;
        j["ui"]["accentColor"] = s.accentHex;

        std::ofstream out(Utils::Utf8ToWide(jsonPath));
        if (!out.is_open()) return false;
        out << j.dump(2);
        return true;
    } catch (const std::exception& e) {
        Utils::LogError(std::string("Config::Save erreur: ") + e.what());
        return false;
    }
}

} // namespace MyERP::Core
