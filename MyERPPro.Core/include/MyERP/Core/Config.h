#pragma once
#include "MyERP/Core/Export.h"
#include "MyERP/Core/Types.h"
#include <string>

namespace MyERP::Core {

class MYERP_CORE_API Config {
public:
    static CompanySettings Load(const std::string& jsonPath);
    static bool Save(const std::string& jsonPath, const CompanySettings& settings);
    static std::string DefaultConfigPath();
};

} // namespace MyERP::Core
