#pragma once
#include "MyERP/Core/Export.h"
#include <string>
#include <vector>

namespace MyERP::Core::Utils {

MYERP_CORE_API std::wstring Utf8ToWide(const std::string& utf8);
MYERP_CORE_API std::string WideToUtf8(const std::wstring& wide);

MYERP_CORE_API std::string GetLocalAppDataDir();
MYERP_CORE_API std::string GetDatabasePath();
MYERP_CORE_API std::string GetDocumentsDir();
MYERP_CORE_API std::string GetBackupsDir();
MYERP_CORE_API std::string GetLogsDir();
MYERP_CORE_API std::string GetExportsDir();
MYERP_CORE_API std::string GetExecutableDir();
MYERP_CORE_API void EnsureDirectoryExists(const std::string& path);

MYERP_CORE_API std::string CurrentDateISO();        // YYYY-MM-DD
MYERP_CORE_API std::string CurrentDateTimeISO();    // YYYY-MM-DD HH:MM:SS
MYERP_CORE_API std::string AddDaysISO(const std::string& isoDate, int days);
MYERP_CORE_API std::string FormatDateFR(const std::string& isoDate); // DD/MM/YYYY
MYERP_CORE_API std::string FormatMoney(double amount, const std::string& symbol = "€");
MYERP_CORE_API std::string FormatPercent(double value);
MYERP_CORE_API double Round2(double value);

MYERP_CORE_API std::string ToLowerUtf8(const std::string& s);
MYERP_CORE_API std::string EscapeCsv(const std::string& field);
MYERP_CORE_API std::string SanitizeFilename(const std::string& name);

MYERP_CORE_API void LogInfo(const std::string& msg);
MYERP_CORE_API void LogError(const std::string& msg);

} // namespace MyERP::Core::Utils
