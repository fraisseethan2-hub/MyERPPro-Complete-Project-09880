#pragma once
#include "MyERP/Reporting/Export.h"
#include "MyERP/Core/Types.h"
#include <string>
#include <vector>

namespace MyERP::Reporting {

class MYERP_REPORTING_API ReportingService {
public:
    // Exports a generic table to UTF-8 BOM CSV (Excel FR friendly ';' delimiter)
    static Core::VoidResult ExportTableCsv(const std::string& filePath,
                                           const std::vector<std::string>& headers,
                                           const std::vector<std::vector<std::string>>& rows);

    // Exports a generic JSON report
    static Core::VoidResult ExportJson(const std::string& filePath,
                                       const std::string& reportTitle,
                                       const std::vector<std::string>& headers,
                                       const std::vector<std::vector<std::string>>& rows);

    // Minimal valid pure-C++ PDF 1.4 generator for French invoices & reports
    static Core::VoidResult ExportSimplePdf(const std::string& filePath,
                                            const std::string& title,
                                            const std::vector<std::string>& lines);

    static Core::VoidResult ExportInvoicePdf(const std::string& filePath,
                                             const Core::CompanySettings& company,
                                             const Core::Invoice& invoice,
                                             const Core::Customer& customer);
};

} // namespace MyERP::Reporting
