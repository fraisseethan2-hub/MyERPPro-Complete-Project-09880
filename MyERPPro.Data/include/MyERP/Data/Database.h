#pragma once
#include "MyERP/Data/Export.h"
#include "MyERP/Core/Types.h"
#include <string>
#include <vector>
#include <functional>
#include <mutex>

struct sqlite3;
struct sqlite3_stmt;

namespace MyERP::Data {

class MYERP_DATA_API Statement {
public:
    Statement(sqlite3* db, const std::string& sql);
    ~Statement();

    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;

    bool Valid() const { return m_stmt != nullptr; }
    void BindInt64(int idx, int64_t val);
    void BindInt(int idx, int val);
    void BindDouble(int idx, double val);
    void BindText(int idx, const std::string& val);
    void BindNull(int idx);

    bool Step();     // true if SQLITE_ROW
    bool ExecDone(); // true if SQLITE_DONE
    void Reset();

    int64_t ColInt64(int col) const;
    int ColInt(int col) const;
    double ColDouble(int col) const;
    std::string ColText(int col) const;

private:
    sqlite3_stmt* m_stmt = nullptr;
};

class MYERP_DATA_API Transaction {
public:
    explicit Transaction(class Database& db);
    ~Transaction();
    void Commit();
    void Rollback();
private:
    Database& m_db;
    bool m_active = false;
};

class MYERP_DATA_API Database {
public:
    Database();
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    Core::VoidResult Open(const std::string& dbPath);
    void Close();
    bool IsOpen() const { return m_db != nullptr; }
    std::string Path() const { return m_path; }
    sqlite3* Raw() const { return m_db; }

    Core::VoidResult Execute(const std::string& sql);
    int64_t LastInsertRowId() const;
    std::string LastError() const;

    Core::VoidResult InitializeSchema();
    Core::VoidResult SeedDemoDataIfEmpty();

    // Backup & Restore using SQLite online backup API
    Core::VoidResult BackupTo(const std::string& destPath);
    Core::VoidResult RestoreFrom(const std::string& srcPath);

    // Cross-module helpers
    void LogActivity(const std::string& username, const std::string& module, const std::string& action, const std::string& details);
    std::vector<Core::ActivityLog> GetRecentActivities(int limit = 25);

    void PushNotification(const std::string& level, const std::string& title, const std::string& message);
    std::vector<Core::NotificationItem> GetNotifications(bool unreadOnly = false, int limit = 50);
    void MarkAllNotificationsRead();

    std::string NextDocumentNumber(const std::string& prefix, const std::string& tableName);

    // Settings key/value store in ApplicationSettings table
    std::string GetSetting(const std::string& key, const std::string& defaultValue = "");
    void SetSetting(const std::string& key, const std::string& value);

    // Users & Auth
    Core::Result<Core::User> AuthenticateUser(const std::string& username, const std::string& password);
    std::vector<Core::User> ListUsers();
    std::vector<Core::Role> ListRoles();
    Core::Result<int64_t> CreateUser(const Core::User& user, const std::string& plainPassword);
    Core::VoidResult UpdateUser(const Core::User& user, const std::string& newPasswordOpt = "");
    Core::VoidResult DeleteUser(int64_t userId);

private:
    sqlite3* m_db = nullptr;
    std::string m_path;
};

} // namespace MyERP::Data
