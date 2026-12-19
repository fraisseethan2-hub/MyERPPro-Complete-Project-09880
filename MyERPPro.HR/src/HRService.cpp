#include "MyERP/HR/HRService.h"
#include "MyERP/Core/Utils.h"

namespace MyERP::HR {

HRService::HRService(Data::Database& db) : m_db(db) {}

std::vector<Core::Employee> HRService::ListEmployees(const std::string& filter) {
    std::vector<Core::Employee> out;
    std::string sql =
        "SELECT id, employee_code, first_name, last_name, email, phone, department, position, contract_type, hire_date, status, indicative_salary, notes FROM Employees ";
    if (!filter.empty()) sql += "WHERE LOWER(first_name) LIKE ? OR LOWER(last_name) LIKE ? OR LOWER(department) LIKE ? ";
    sql += "ORDER BY last_name, first_name;";
    Data::Statement st(m_db.Raw(), sql);
    if (!filter.empty()) {
        std::string pat = "%" + Core::Utils::ToLowerUtf8(filter) + "%";
        st.BindText(1, pat); st.BindText(2, pat); st.BindText(3, pat);
    }
    while (st.Step()) {
        Core::Employee e;
        e.id = st.ColInt64(0); e.employeeCode = st.ColText(1); e.firstName = st.ColText(2);
        e.lastName = st.ColText(3); e.email = st.ColText(4); e.phone = st.ColText(5);
        e.department = st.ColText(6); e.position = st.ColText(7); e.contractType = st.ColText(8);
        e.hireDate = st.ColText(9); e.status = st.ColText(10); e.indicativeSalary = st.ColDouble(11);
        e.notes = st.ColText(12);
        out.push_back(std::move(e));
    }
    return out;
}

Core::Result<int64_t> HRService::CreateEmployee(const Core::Employee& e, const std::string& username) {
    if (e.firstName.empty() || e.lastName.empty()) return Core::Result<int64_t>::Failure("Nom et prénom requis.");
    std::string code = e.employeeCode;
    if (code.empty()) {
        Data::Statement cnt(m_db.Raw(), "SELECT COUNT(*) + 1 FROM Employees;");
        int n = cnt.Step() ? cnt.ColInt(0) : 1;
        char buf[32]{}; snprintf(buf, sizeof(buf), "EMP-%03d", n);
        code = buf;
    }
    Data::Statement st(m_db.Raw(),
        "INSERT INTO Employees(employee_code, first_name, last_name, email, phone, department, position, contract_type, hire_date, status, indicative_salary, notes) "
        "VALUES(?,?,?,?,?,?,?,?,?,?,?,?);");
    st.BindText(1, code); st.BindText(2, e.firstName); st.BindText(3, e.lastName);
    st.BindText(4, e.email); st.BindText(5, e.phone); st.BindText(6, e.department);
    st.BindText(7, e.position); st.BindText(8, e.contractType.empty() ? "CDI" : e.contractType);
    st.BindText(9, e.hireDate.empty() ? Core::Utils::CurrentDateISO() : e.hireDate);
    st.BindText(10, e.status.empty() ? "Actif" : e.status);
    st.BindDouble(11, e.indicativeSalary); st.BindText(12, e.notes);
    if (!st.ExecDone()) return Core::Result<int64_t>::Failure(m_db.LastError());
    int64_t id = m_db.LastInsertRowId();
    m_db.LogActivity(username, "RH", "Création salarié", code + " - " + e.firstName + " " + e.lastName);
    return Core::Result<int64_t>::Success(id);
}

Core::VoidResult HRService::UpdateEmployee(const Core::Employee& e, const std::string& username) {
    Data::Statement st(m_db.Raw(),
        "UPDATE Employees SET first_name=?, last_name=?, email=?, phone=?, department=?, position=?, contract_type=?, hire_date=?, status=?, indicative_salary=?, notes=? WHERE id=?;");
    st.BindText(1, e.firstName); st.BindText(2, e.lastName); st.BindText(3, e.email);
    st.BindText(4, e.phone); st.BindText(5, e.department); st.BindText(6, e.position);
    st.BindText(7, e.contractType); st.BindText(8, e.hireDate); st.BindText(9, e.status);
    st.BindDouble(10, e.indicativeSalary); st.BindText(11, e.notes); st.BindInt64(12, e.id);
    if (!st.ExecDone()) return Core::VoidResult::Failure(m_db.LastError());
    m_db.LogActivity(username, "RH", "Modification salarié", e.firstName + " " + e.lastName);
    return Core::VoidResult::Success();
}

Core::VoidResult HRService::DeleteEmployee(int64_t id, const std::string& username) {
    Data::Statement st(m_db.Raw(), "DELETE FROM Employees WHERE id=?;");
    st.BindInt64(1, id);
    if (!st.ExecDone()) return Core::VoidResult::Failure(m_db.LastError());
    m_db.LogActivity(username, "RH", "Suppression salarié", "ID " + std::to_string(id));
    return Core::VoidResult::Success();
}

std::vector<Core::LeaveRequest> HRService::ListLeaveRequests() {
    std::vector<Core::LeaveRequest> out;
    Data::Statement st(m_db.Raw(),
        "SELECT l.id, l.employee_id, e.first_name || ' ' || e.last_name, l.leave_type, l.start_date, l.end_date, l.status, l.comment "
        "FROM LeaveRequests l JOIN Employees e ON e.id = l.employee_id ORDER BY l.id DESC;");
    while (st.Step()) {
        out.push_back({st.ColInt64(0), st.ColInt64(1), st.ColText(2), st.ColText(3),
                       st.ColText(4), st.ColText(5), st.ColText(6), st.ColText(7)});
    }
    return out;
}

Core::Result<int64_t> HRService::CreateLeaveRequest(const Core::LeaveRequest& lr, const std::string& username) {
    Data::Statement st(m_db.Raw(), "INSERT INTO LeaveRequests(employee_id, leave_type, start_date, end_date, status, comment) VALUES(?,?,?,?,?,?);");
    st.BindInt64(1, lr.employeeId); st.BindText(2, lr.leaveType); st.BindText(3, lr.startDate);
    st.BindText(4, lr.endDate); st.BindText(5, "En attente"); st.BindText(6, lr.comment);
    if (!st.ExecDone()) return Core::Result<int64_t>::Failure(m_db.LastError());
    m_db.LogActivity(username, "RH", "Demande congé", lr.leaveType + " (" + lr.startDate + ")");
    return Core::Result<int64_t>::Success(m_db.LastInsertRowId());
}

Core::VoidResult HRService::UpdateLeaveStatus(int64_t id, const std::string& status, const std::string& username) {
    Data::Statement st(m_db.Raw(), "UPDATE LeaveRequests SET status = ? WHERE id = ?;");
    st.BindText(1, status); st.BindInt64(2, id);
    if (!st.ExecDone()) return Core::VoidResult::Failure(m_db.LastError());
    m_db.LogActivity(username, "RH", "Décision congé", "ID " + std::to_string(id) + " -> " + status);
    return Core::VoidResult::Success();
}

} // namespace MyERP::HR
