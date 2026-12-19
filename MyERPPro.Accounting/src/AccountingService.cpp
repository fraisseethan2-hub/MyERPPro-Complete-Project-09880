#include "MyERP/Accounting/AccountingService.h"
#include "MyERP/Core/Utils.h"
#include <cmath>

namespace MyERP::Accounting {

AccountingService::AccountingService(Data::Database& db) : m_db(db) {}

std::vector<Core::AccountingAccount> AccountingService::ListAccounts() {
    std::vector<Core::AccountingAccount> out;
    Data::Statement st(m_db.Raw(), "SELECT code, label, account_class FROM AccountingAccounts ORDER BY code;");
    while (st.Step()) out.push_back({st.ColText(0), st.ColText(1), st.ColText(2)});
    return out;
}

Core::VoidResult AccountingService::AddAccount(const Core::AccountingAccount& acc) {
    Data::Statement st(m_db.Raw(), "INSERT OR REPLACE INTO AccountingAccounts(code, label, account_class) VALUES(?,?,?);");
    st.BindText(1, acc.code); st.BindText(2, acc.label); st.BindText(3, acc.accountClass);
    if (!st.ExecDone()) return Core::VoidResult::Failure(m_db.LastError());
    return Core::VoidResult::Success();
}

std::vector<Core::AccountingEntry> AccountingService::ListEntries(const std::string& journalFilter, int limit) {
    std::vector<Core::AccountingEntry> out;
    std::string sql =
        "SELECT e.id, e.entry_date, e.journal_code, e.account_code, COALESCE(a.label,''), e.reference, e.label, e.debit, e.credit, e.reconciled, e.validated "
        "FROM AccountingEntries e LEFT JOIN AccountingAccounts a ON a.code = e.account_code ";
    if (!journalFilter.empty()) sql += "WHERE e.journal_code = ? ";
    sql += "ORDER BY e.entry_date DESC, e.id DESC LIMIT ?;";
    Data::Statement st(m_db.Raw(), sql);
    int idx = 1;
    if (!journalFilter.empty()) st.BindText(idx++, journalFilter);
    st.BindInt(idx, limit);
    while (st.Step()) {
        Core::AccountingEntry e;
        e.id = st.ColInt64(0); e.entryDate = st.ColText(1); e.journalCode = st.ColText(2);
        e.accountCode = st.ColText(3); e.accountLabel = st.ColText(4); e.reference = st.ColText(5);
        e.label = st.ColText(6); e.debit = st.ColDouble(7); e.credit = st.ColDouble(8);
        e.reconciled = st.ColInt(9) != 0; e.validated = st.ColInt(10) != 0;
        out.push_back(std::move(e));
    }
    return out;
}

Core::Result<int64_t> AccountingService::AddEntry(const Core::AccountingEntry& e, const std::string& username) {
    if (e.accountCode.empty() || e.label.empty()) return Core::Result<int64_t>::Failure("Compte et libellé requis.");
    Data::Statement st(m_db.Raw(),
        "INSERT INTO AccountingEntries(entry_date, journal_code, account_code, reference, label, debit, credit, reconciled, validated) "
        "VALUES(?,?,?,?,?,?,?,?,?);");
    st.BindText(1, e.entryDate.empty() ? Core::Utils::CurrentDateISO() : e.entryDate);
    st.BindText(2, e.journalCode.empty() ? "OD" : e.journalCode);
    st.BindText(3, e.accountCode); st.BindText(4, e.reference); st.BindText(5, e.label);
    st.BindDouble(6, e.debit); st.BindDouble(7, e.credit);
    st.BindInt(8, e.reconciled ? 1 : 0); st.BindInt(9, e.validated ? 1 : 0);
    if (!st.ExecDone()) return Core::Result<int64_t>::Failure(m_db.LastError());
    int64_t id = m_db.LastInsertRowId();
    m_db.LogActivity(username, "Comptabilité", "Écriture", e.journalCode + " " + e.accountCode + " - " + e.label);
    return Core::Result<int64_t>::Success(id);
}

Core::VoidResult AccountingService::ToggleReconciled(int64_t entryId, bool reconciled, const std::string& username) {
    Data::Statement st(m_db.Raw(), "UPDATE AccountingEntries SET reconciled = ? WHERE id = ?;");
    st.BindInt(1, reconciled ? 1 : 0); st.BindInt64(2, entryId);
    if (!st.ExecDone()) return Core::VoidResult::Failure(m_db.LastError());
    m_db.LogActivity(username, "Comptabilité", "Rapprochement", "ID " + std::to_string(entryId));
    return Core::VoidResult::Success();
}

std::vector<Core::TrialBalanceRow> AccountingService::ComputeTrialBalance() {
    std::vector<Core::TrialBalanceRow> out;
    Data::Statement st(m_db.Raw(),
        "SELECT e.account_code, COALESCE(a.label,''), SUM(e.debit), SUM(e.credit) "
        "FROM AccountingEntries e LEFT JOIN AccountingAccounts a ON a.code = e.account_code "
        "GROUP BY e.account_code ORDER BY e.account_code;");
    while (st.Step()) {
        Core::TrialBalanceRow r;
        r.accountCode = st.ColText(0);
        r.accountLabel = st.ColText(1);
        r.totalDebit = Core::Utils::Round2(st.ColDouble(2));
        r.totalCredit = Core::Utils::Round2(st.ColDouble(3));
        double diff = r.totalDebit - r.totalCredit;
        if (diff >= 0) { r.balanceDebit = Core::Utils::Round2(diff); r.balanceCredit = 0.0; }
        else { r.balanceDebit = 0.0; r.balanceCredit = Core::Utils::Round2(-diff); }
        out.push_back(std::move(r));
    }
    return out;
}

Core::FinancialSummary AccountingService::ComputeFinancialSummary() {
    Core::FinancialSummary s;
    auto bal = ComputeTrialBalance();
    for (const auto& r : bal) {
        if (r.accountCode.rfind("7", 0) == 0) s.totalRevenue += (r.totalCredit - r.totalDebit);
        else if (r.accountCode.rfind("6", 0) == 0) s.totalExpenses += (r.totalDebit - r.totalCredit);
        else if (r.accountCode.rfind("512", 0) == 0 || r.accountCode.rfind("530", 0) == 0) s.cashBalance += (r.totalDebit - r.totalCredit);
        else if (r.accountCode.rfind("411", 0) == 0) s.receivables += (r.totalDebit - r.totalCredit);
        else if (r.accountCode.rfind("401", 0) == 0) s.payables += (r.totalCredit - r.totalDebit);
    }
    s.totalRevenue = Core::Utils::Round2(s.totalRevenue);
    s.totalExpenses = Core::Utils::Round2(s.totalExpenses);
    s.netResult = Core::Utils::Round2(s.totalRevenue - s.totalExpenses);
    s.cashBalance = Core::Utils::Round2(s.cashBalance);
    s.receivables = Core::Utils::Round2(s.receivables);
    s.payables = Core::Utils::Round2(s.payables);
    s.totalAssets = Core::Utils::Round2(s.cashBalance + s.receivables);
    s.totalLiabilities = s.payables;
    return s;
}

bool AccountingService::IsJournalBalanced(double& outTotalDebit, double& outTotalCredit) {
    Data::Statement st(m_db.Raw(), "SELECT COALESCE(SUM(debit),0), COALESCE(SUM(credit),0) FROM AccountingEntries;");
    outTotalDebit = 0.0; outTotalCredit = 0.0;
    if (st.Step()) {
        outTotalDebit = Core::Utils::Round2(st.ColDouble(0));
        outTotalCredit = Core::Utils::Round2(st.ColDouble(1));
    }
    return std::fabs(outTotalDebit - outTotalCredit) < 0.01;
}

} // namespace MyERP::Accounting
