#include "MyERP/Security/SecurityManager.h"
#include <windows.h>
#include <bcrypt.h>
#include <vector>
#include <sstream>
#include <iomanip>
#include <cstdint>

namespace MyERP::Security {

namespace {

std::string BytesToHex(const std::vector<uint8_t>& bytes) {
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (uint8_t b : bytes) oss << std::setw(2) << static_cast<int>(b);
    return oss.str();
}

std::vector<uint8_t> HexToBytes(const std::string& hex) {
    std::vector<uint8_t> out;
    if (hex.size() % 2 != 0) return out;
    out.reserve(hex.size() / 2);
    for (size_t i = 0; i < hex.size(); i += 2) {
        uint8_t val = static_cast<uint8_t>(std::stoul(hex.substr(i, 2), nullptr, 16));
        out.push_back(val);
    }
    return out;
}

std::vector<uint8_t> DerivePBKDF2(const std::string& password, const std::vector<uint8_t>& salt, int iterations, size_t keyLen) {
    BCRYPT_ALG_HANDLE hAlg = nullptr;
    std::vector<uint8_t> derived(keyLen, 0);
    if (!BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, nullptr, BCRYPT_ALG_HANDLE_HMAC_FLAG))) {
        return {};
    }
    NTSTATUS status = BCryptDeriveKeyPBKDF2(
        hAlg,
        reinterpret_cast<PUCHAR>(const_cast<char*>(password.data())),
        static_cast<ULONG>(password.size()),
        const_cast<PUCHAR>(salt.data()),
        static_cast<ULONG>(salt.size()),
        static_cast<ULONGLONG>(iterations),
        derived.data(),
        static_cast<ULONG>(derived.size()),
        0
    );
    BCryptCloseAlgorithmProvider(hAlg, 0);
    if (!BCRYPT_SUCCESS(status)) return {};
    return derived;
}

bool ConstantTimeEqual(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b) {
    if (a.size() != b.size() || a.empty()) return false;
    uint8_t diff = 0;
    for (size_t i = 0; i < a.size(); ++i) diff |= static_cast<uint8_t>(a[i] ^ b[i]);
    return diff == 0;
}

} // namespace

std::string SecurityManager::HashPassword(const std::string& password, int iterations) {
    if (iterations < 10000) iterations = 100000;
    std::vector<uint8_t> salt(16, 0);
    BCryptGenRandom(nullptr, salt.data(), static_cast<ULONG>(salt.size()), BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    auto derived = DerivePBKDF2(password, salt, iterations, 32);
    if (derived.empty()) return {};
    return "pbkdf2$" + std::to_string(iterations) + "$" + BytesToHex(salt) + "$" + BytesToHex(derived);
}

bool SecurityManager::VerifyPassword(const std::string& password, const std::string& storedHash) {
    // Expected: pbkdf2$iterations$saltHex$hashHex
    std::istringstream iss(storedHash);
    std::string scheme, iterStr, saltHex, hashHex;
    if (!std::getline(iss, scheme, '$') || scheme != "pbkdf2") return false;
    if (!std::getline(iss, iterStr, '$')) return false;
    if (!std::getline(iss, saltHex, '$')) return false;
    if (!std::getline(iss, hashHex, '$')) return false;

    int iterations = 0;
    try { iterations = std::stoi(iterStr); } catch (...) { return false; }
    if (iterations <= 0) return false;

    auto salt = HexToBytes(saltHex);
    auto expected = HexToBytes(hashHex);
    auto actual = DerivePBKDF2(password, salt, iterations, expected.size());
    return ConstantTimeEqual(expected, actual);
}

int SecurityManager::GetPermissionMask(const std::string& roleCode, Core::ModuleId m) {
    using A = Core::PermissionAction;
    using M = Core::ModuleId;
    constexpr int V = static_cast<int>(A::View);
    constexpr int C = static_cast<int>(A::Create);
    constexpr int E = static_cast<int>(A::Edit);
    constexpr int D = static_cast<int>(A::Delete);
    constexpr int X = static_cast<int>(A::Export);
    constexpr int VAL = static_cast<int>(A::Validate);
    constexpr int ALL = V | C | E | D | X | VAL;

    if (roleCode == "ADMIN") return ALL;

    if (roleCode == "DIRECTION") {
        if (m == M::Users || m == M::Settings) return V;
        return V | X | VAL | C | E;
    }

    if (roleCode == "ACCOUNTING") {
        switch (m) {
            case M::Dashboard:
            case M::Reports: return V | X;
            case M::Invoicing:
            case M::Accounting: return ALL;
            case M::Customers:
            case M::Purchases:
            case M::Documents: return V | C | E | X;
            default: return 0;
        }
    }

    if (roleCode == "SALES") {
        switch (m) {
            case M::Dashboard: return V;
            case M::Customers:
            case M::Sales:
            case M::Invoicing: return V | C | E | X | VAL;
            case M::Inventory: return V;
            case M::Documents:
            case M::Projects: return V | C | E;
            case M::Reports: return V | X;
            default: return 0;
        }
    }

    if (roleCode == "INVENTORY") {
        switch (m) {
            case M::Dashboard: return V;
            case M::Inventory: return ALL;
            case M::Purchases: return V | C | E | VAL;
            case M::Documents: return V | C | E;
            case M::Reports: return V | X;
            default: return 0;
        }
    }

    if (roleCode == "HR") {
        switch (m) {
            case M::Dashboard: return V;
            case M::HR: return ALL;
            case M::Documents: return V | C | E | X;
            case M::Reports: return V | X;
            default: return 0;
        }
    }

    // VIEWER (Consultation)
    if (roleCode == "VIEWER") {
        if (m == M::HR || m == M::Users || m == M::Settings) return 0;
        return V | X;
    }

    return 0;
}

bool SecurityManager::HasPermission(const std::string& roleCode, Core::ModuleId module, Core::PermissionAction action) {
    int mask = GetPermissionMask(roleCode, module);
    return (mask & static_cast<int>(action)) == static_cast<int>(action);
}

std::string SecurityManager::RoleDisplayName(const std::string& roleCode) {
    if (roleCode == "ADMIN") return "Administrateur";
    if (roleCode == "DIRECTION") return "Direction";
    if (roleCode == "ACCOUNTING") return "Comptabilité";
    if (roleCode == "SALES") return "Commercial";
    if (roleCode == "INVENTORY") return "Gestionnaire de stock";
    if (roleCode == "HR") return "Ressources humaines";
    if (roleCode == "VIEWER") return "Consultation";
    return roleCode;
}

void SecurityManager::StartSession(const Core::User& user) {
    m_currentUser = user;
    m_authenticated = true;
}

void SecurityManager::EndSession() {
    m_currentUser = {};
    m_authenticated = false;
}

bool SecurityManager::IsAuthenticated() const { return m_authenticated; }
const Core::User& SecurityManager::CurrentUser() const { return m_currentUser; }

bool SecurityManager::CanAccess(Core::ModuleId module, Core::PermissionAction action) const {
    if (!m_authenticated) return false;
    return HasPermission(m_currentUser.roleCode, module, action);
}

} // namespace MyERP::Security
