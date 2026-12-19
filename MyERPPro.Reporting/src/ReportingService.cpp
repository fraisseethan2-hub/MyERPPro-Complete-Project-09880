#include "MyERP/Reporting/ReportingService.h"
#include "MyERP/Core/Utils.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <sstream>
#include <vector>

namespace MyERP::Reporting {

namespace {
std::string PdfEscapeAscii(const std::string& utf8) {
    // Convert common French accented UTF-8 characters to WinAnsi/PDF-safe equivalents
    std::string out;
    for (size_t i = 0; i < utf8.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(utf8[i]);
        if (c == '(' || c == ')' || c == '\\') { out.push_back('\\'); out.push_back(static_cast<char>(c)); }
        else if (c < 128) out.push_back(static_cast<char>(c));
        else if (c == 0xC3 && i + 1 < utf8.size()) {
            unsigned char n = static_cast<unsigned char>(utf8[++i]);
            switch (n) {
                case 0xA9: case 0xA8: case 0xAA: case 0xAB: out.push_back('e'); break;
                case 0x89: case 0x88: case 0x8A: out.push_back('E'); break;
                case 0xA0: case 0xA2: case 0xA4: out.push_back('a'); break;
                case 0x80: case 0x82: out.push_back('A'); break;
                case 0xA7: out.push_back('c'); break;
                case 0xAE: case 0xAF: out.push_back('i'); break;
                case 0xB4: case 0xB6: out.push_back('o'); break;
                case 0xB9: case 0xBB: case 0xBC: out.push_back('u'); break;
                default: out.push_back(' '); break;
            }
        } else if (c == 0xE2 && i + 2 < utf8.size()) {
            unsigned char n1 = static_cast<unsigned char>(utf8[i + 1]);
            unsigned char n2 = static_cast<unsigned char>(utf8[i + 2]);
            if (n1 == 0x82 && n2 == 0xAC) { out += "EUR"; i += 2; }
            else { i += 2; }
        }
    }
    return out;
}
} // namespace

Core::VoidResult ReportingService::ExportTableCsv(const std::string& filePath,
                                                  const std::vector<std::string>& headers,
                                                  const std::vector<std::vector<std::string>>& rows) {
    std::ofstream f(Core::Utils::Utf8ToWide(filePath), std::ios::binary);
    if (!f.is_open()) return Core::VoidResult::Failure("Impossible de créer le fichier CSV.");
    // UTF-8 BOM for Microsoft Excel
    f.write("\xEF\xBB\xBF", 3);
    for (size_t i = 0; i < headers.size(); ++i) {
        if (i > 0) f << ";";
        f << Core::Utils::EscapeCsv(headers[i]);
    }
    f << "\r\n";
    for (const auto& r : rows) {
        for (size_t i = 0; i < r.size(); ++i) {
            if (i > 0) f << ";";
            f << Core::Utils::EscapeCsv(r[i]);
        }
        f << "\r\n";
    }
    return Core::VoidResult::Success();
}

Core::VoidResult ReportingService::ExportJson(const std::string& filePath,
                                              const std::string& reportTitle,
                                              const std::vector<std::string>& headers,
                                              const std::vector<std::vector<std::string>>& rows) {
    nlohmann::json root;
    root["title"] = reportTitle;
    root["generatedAt"] = Core::Utils::CurrentDateTimeISO();
    root["rowCount"] = rows.size();
    nlohmann::json arr = nlohmann::json::array();
    for (const auto& r : rows) {
        nlohmann::json obj;
        for (size_t i = 0; i < headers.size() && i < r.size(); ++i) obj[headers[i]] = r[i];
        arr.push_back(std::move(obj));
    }
    root["rows"] = std::move(arr);
    std::ofstream f(Core::Utils::Utf8ToWide(filePath));
    if (!f.is_open()) return Core::VoidResult::Failure("Impossible de créer le fichier JSON.");
    f << root.dump(2);
    return Core::VoidResult::Success();
}

Core::VoidResult ReportingService::ExportSimplePdf(const std::string& filePath,
                                                   const std::string& title,
                                                   const std::vector<std::string>& lines) {
    std::ostringstream content;
    content << "BT\n/F1 16 Tf\n50 790 Td\n(" << PdfEscapeAscii(title) << ") Tj\n";
    content << "/F1 9 Tf\n0 -22 Td\n(Genere par My ERP Pro le " << Core::Utils::CurrentDateTimeISO() << ") Tj\n";
    content << "0 -14 Td\n(-------------------------------------------------------------------------------------) Tj\n";
    content << "/F1 10 Tf\n";
    int y = 740;
    for (const auto& l : lines) {
        if (y < 55) break;
        content << "0 -15 Td\n(" << PdfEscapeAscii(l) << ") Tj\n";
        y -= 15;
    }
    content << "ET\n";
    std::string streamData = content.str();

    std::vector<std::string> objects;
    objects.push_back("1 0 obj\n<< /Type /Catalog /Pages 2 0 R >>\nendobj\n");
    objects.push_back("2 0 obj\n<< /Type /Pages /Kids [3 0 R] /Count 1 >>\nendobj\n");
    objects.push_back("3 0 obj\n<< /Type /Page /Parent 2 0 R /MediaBox [0 0 595 842] /Resources << /Font << /F1 4 0 R >> >> /Contents 5 0 R >>\nendobj\n");
    objects.push_back("4 0 obj\n<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica >>\nendobj\n");
    objects.push_back("5 0 obj\n<< /Length " + std::to_string(streamData.size()) + " >>\nstream\n" + streamData + "endstream\nendobj\n");

    std::ofstream f(Core::Utils::Utf8ToWide(filePath), std::ios::binary);
    if (!f.is_open()) return Core::VoidResult::Failure("Impossible de créer le fichier PDF.");

    std::string pdf = "%PDF-1.4\n";
    std::vector<size_t> offsets;
    offsets.push_back(0);
    for (const auto& obj : objects) {
        offsets.push_back(pdf.size());
        pdf += obj;
    }
    size_t xrefPos = pdf.size();
    pdf += "xref\n0 " + std::to_string(objects.size() + 1) + "\n";
    pdf += "0000000000 65535 f \n";
    for (size_t i = 1; i < offsets.size(); ++i) {
        char buf[32]{};
        snprintf(buf, sizeof(buf), "%010zu 00000 n \n", offsets[i]);
        pdf += buf;
    }
    pdf += "trailer\n<< /Size " + std::to_string(objects.size() + 1) + " /Root 1 0 R >>\n";
    pdf += "startxref\n" + std::to_string(xrefPos) + "\n%%EOF\n";
    f.write(pdf.data(), static_cast<std::streamsize>(pdf.size()));
    return Core::VoidResult::Success();
}

Core::VoidResult ReportingService::ExportInvoicePdf(const std::string& filePath,
                                                    const Core::CompanySettings& company,
                                                    const Core::Invoice& invoice,
                                                    const Core::Customer& customer) {
    std::vector<std::string> lines;
    lines.push_back("EMETTEUR : " + company.name + " (" + company.legalForm + ")");
    lines.push_back("Adresse  : " + company.address + ", " + company.postalCode + " " + company.city);
    lines.push_back("SIRET    : " + company.siret + " | TVA : " + company.vatNumber);
    lines.push_back("-------------------------------------------------------------------------------------");
    lines.push_back("CLIENT   : " + customer.companyName);
    lines.push_back("Contact  : " + customer.contactName + " | Email : " + customer.email);
    lines.push_back("Adresse  : " + customer.address + ", " + customer.postalCode + " " + customer.city);
    lines.push_back("-------------------------------------------------------------------------------------");
    lines.push_back("Document : " + invoice.docType + " N° " + invoice.number);
    lines.push_back("Emission : " + Core::Utils::FormatDateFR(invoice.issueDate) +
                    " | Echeance : " + Core::Utils::FormatDateFR(invoice.dueDate) +
                    " | Statut : " + invoice.status);
    lines.push_back("-------------------------------------------------------------------------------------");
    lines.push_back("DESCRIPTION                              QTE     PU HT       TVA       TOTAL HT");
    for (const auto& l : invoice.lines) {
        char buf[160]{};
        std::string desc = l.description.substr(0, 36);
        snprintf(buf, sizeof(buf), "%-38s %6.2f %9.2f %6.1f%% %12.2f EUR",
                 desc.c_str(), l.quantity, l.unitPrice, l.vatRate, l.totalHT);
        lines.push_back(buf);
    }
    lines.push_back("-------------------------------------------------------------------------------------");
    lines.push_back("TOTAL HT  : " + Core::Utils::FormatMoney(invoice.totalHT, "EUR"));
    lines.push_back("TOTAL TVA : " + Core::Utils::FormatMoney(invoice.totalVAT, "EUR"));
    lines.push_back("TOTAL TTC : " + Core::Utils::FormatMoney(invoice.totalTTC, "EUR"));
    lines.push_back("PAYE      : " + Core::Utils::FormatMoney(invoice.amountPaid, "EUR"));
    lines.push_back("RESTE DU  : " + Core::Utils::FormatMoney(invoice.totalTTC - invoice.amountPaid, "EUR"));
    lines.push_back("");
    lines.push_back("Note e-facturation : " + invoice.eInvoiceStatus + " (non certifie PDP/PPF)");
    return ExportSimplePdf(filePath, invoice.docType + " " + invoice.number, lines);
}

} // namespace MyERP::Reporting
