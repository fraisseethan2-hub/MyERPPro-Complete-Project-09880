#include "MyERP/Core/Utils.h"
#include <windows.h>
#include <shlobj.h>
#include <filesystem>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <cmath>
#include <fstream>
#include <mutex>
#include <algorithm>
#include <cctype>

namespace fs = std::filesystem;

namespace MyERP::Core::Utils {

namespace {
std::mutex g_logMutex;
}

std::wstring Utf8ToWide(const std::string& utf8) {
    if (utf8.empty()) return {};
    int size = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()), nullptr, 0);
    if (size <= 0) return {};
    std::wstring wide(size, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()), wide.data(), size);
    return wide;
}

std::string WideToUtf8(const std::wstring& wide) {
    if (wide.empty()) return {};
    int size = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
    if (size <= 0) return {};
    std::string utf8(size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()), utf8.data(), size, nullptr, nullptr);
    return utf8;
}

void EnsureDirectoryExists(const std::string& path) {
    if (path.empty()) return;
    std::error_code ec;
    fs::create_directories(Utf8ToWide(path), ec);
}

std::string GetLocalAppDataDir() {
    PWSTR raw = nullptr;
    std::string base;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &raw)) && raw) {
        base = WideToUtf8(raw) + "\\MyERPPro";
        CoTaskMemFree(raw);
    } else {
        base = "C:\\Temp\\MyERPPro";
    }
    EnsureDirectoryExists(base);
    return base;
}

std::string GetDatabasePath() {
    return GetLocalAppDataDir() + "\\myerppro.db";
}

std::string GetDocumentsDir() {
    std::string p = GetLocalAppDataDir() + "\\Documents";
    EnsureDirectoryExists(p);
    return p;
}

std::string GetBackupsDir() {
    std::string p = GetLocalAppDataDir() + "\\Backups";
    EnsureDirectoryExists(p);
    return p;
}

std::string GetLogsDir() {
    std::string p = GetLocalAppDataDir() + "\\Logs";
    EnsureDirectoryExists(p);
    return p;
}

std::string GetExportsDir() {
    std::string p = GetLocalAppDataDir() + "\\Exports";
    EnsureDirectoryExists(p);
    return p;
}

std::string GetExecutableDir() {
    wchar_t buf[MAX_PATH]{};
    DWORD len = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    if (len == 0) return ".";
    fs::path p(buf);
    return WideToUtf8(p.parent_path().wstring());
}

std::string CurrentDateISO() {
    std::time_t now = std::time(nullptr);
    std::tm tm{};
    localtime_s(&tm, &now);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d");
    return oss.str();
}

std::string CurrentDateTimeISO() {
    std::time_t now = std::time(nullptr);
    std::tm tm{};
    localtime_s(&tm, &now);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

std::string AddDaysISO(const std::string& isoDate, int days) {
    std::tm tm{};
    std::istringstream iss(isoDate);
    iss >> std::get_time(&tm, "%Y-%m-%d");
    if (iss.fail()) return CurrentDateISO();
    tm.tm_mday += days;
    tm.tm_isdst = -1;
    std::time_t t = std::mktime(&tm);
    std::tm out{};
    localtime_s(&out, &t);
    std::ostringstream oss;
    oss << std::put_time(&out, "%Y-%m-%d");
    return oss.str();
}

std::string FormatDateFR(const std::string& isoDate) {
    if (isoDate.size() >= 10 && isoDate[4] == '-' && isoDate[7] == '-') {
        return isoDate.substr(8, 2) + "/" + isoDate.substr(5, 2) + "/" + isoDate.substr(0, 4);
    }
    return isoDate;
}

double Round2(double value) {
    return std::round(value * 100.0) / 100.0;
}

std::string FormatMoney(double amount, const std::string& symbol) {
    double v = Round2(amount);
    bool neg = v < 0.0;
    if (neg) v = -v;
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << v;
    std::string raw = oss.str();
    auto dot = raw.find('.');
    std::string intPart = raw.substr(0, dot);
    std::string decPart = raw.substr(dot + 1);

    std::string grouped;
    int count = 0;
    for (int i = static_cast<int>(intPart.size()) - 1; i >= 0; --i) {
        if (count > 0 && count % 3 == 0) grouped.push_back(' ');
        grouped.push_back(intPart[i]);
        ++count;
    }
    std::reverse(grouped.begin(), grouped.end());
    return (neg ? "-" : "") + grouped + "," + decPart + " " + symbol;
}

std::string FormatPercent(double value) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << value << " %";
    return oss.str();
}

std::string ToLowerUtf8(const std::string& s) {
    std::string out = s;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return out;
}

std::string EscapeCsv(const std::string& field) {
    bool needsQuote = field.find_first_of(";,\"\n\r") != std::string::npos;
    if (!needsQuote) return field;
    std::string out = "\"";
    for (char c : field) {
        if (c == '\"') out += "\"\"";
        else out.push_back(c);
    }
    out.push_back('\"');
    return out;
}

std::string SanitizeFilename(const std::string& name) {
    std::string out;
    for (char c : name) {
        if (std::string("<>:\"/\\|?*").find(c) != std::string::npos) out.push_back('_');
        else out.push_back(c);
    }
    return out.empty() ? "document" : out;
}

void LogLine(const char* level, const std::string& msg) {
    std::lock_guard<std::mutex> lock(g_logMutex);
    std::string logFile = GetLogsDir() + "\\myerppro_" + CurrentDateISO() + ".log";
    std::ofstream f(Utf8ToWide(logFile), std::ios::app);
    if (f.is_open()) {
        f << "[" << CurrentDateTimeISO() << "] [" << level << "] " << msg << "\n";
    }
}

void LogInfo(const std::string& msg) { LogLine("INFO", msg); }
void LogError(const std::string& msg) { LogLine("ERROR", msg); }

} // namespace MyERP::Core::Utils
