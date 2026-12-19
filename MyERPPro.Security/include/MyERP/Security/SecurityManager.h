#pragma once
#include "MyERP/Security/Export.h"
#include "MyERP/Core/Types.h"
#include <string>

namespace MyERP::Security {

class MYERP_SECURITY_API SecurityManager {
public:
    // Native Windows CNG PBKDF2-HMAC-SHA256 hashing
    static std::string HashPassword(const std::string& password, int iterations = 100000);
    static bool VerifyPassword(const std::string& password, const std::string& storedHash);

    // RBAC permission matrix
    static bool HasPermission(const std::string& roleCode, Core::ModuleId module, Core::PermissionAction action);
    static int GetPermissionMask(const std::string& roleCode, Core::ModuleId module);
    static std::string RoleDisplayName(const std::string& roleCode);

    // Active session management
    void StartSession(const Core::User& user);
    void EndSession();
    bool IsAuthenticated() const;
    const Core::User& CurrentUser() const;
    bool CanAccess(Core::ModuleId module, Core::PermissionAction action = Core::PermissionAction::View) const;

private:
    bool m_authenticated = false;
    Core::User m_currentUser{};
};

} // namespace MyERP::Security
