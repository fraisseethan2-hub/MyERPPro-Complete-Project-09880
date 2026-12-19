#pragma once
#include "MyERP/HR/Export.h"
#include "MyERP/Core/Types.h"
#include "MyERP/Data/Database.h"
#include <vector>
#include <string>

namespace MyERP::HR {

class MYERP_HR_API HRService {
public:
    explicit HRService(Data::Database& db);

    std::vector<Core::Employee> ListEmployees(const std::string& filter = "");
    Core::Result<int64_t> CreateEmployee(const Core::Employee& e, const std::string& username);
    Core::VoidResult UpdateEmployee(const Core::Employee& e, const std::string& username);
    Core::VoidResult DeleteEmployee(int64_t id, const std::string& username);

    std::vector<Core::LeaveRequest> ListLeaveRequests();
    Core::Result<int64_t> CreateLeaveRequest(const Core::LeaveRequest& lr, const std::string& username);
    Core::VoidResult UpdateLeaveStatus(int64_t id, const std::string& status, const std::string& username);

private:
    Data::Database& m_db;
};

} // namespace MyERP::HR
