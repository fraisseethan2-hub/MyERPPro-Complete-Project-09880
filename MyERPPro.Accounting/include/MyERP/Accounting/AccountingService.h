#pragma once
#include "MyERP/Accounting/Export.h"
#include "MyERP/Core/Types.h"
#include "MyERP/Data/Database.h"
#include <vector>
#include <string>

namespace MyERP::Accounting {

class MYERP_ACCOUNTING_API AccountingService {
public:
    explicit AccountingService(Data::Database& db);

    std::vector<Core::AccountingAccount> ListAccounts();
    Core::VoidResult AddAccount(const Core::AccountingAccount& acc);

    std::vector<Core::AccountingEntry> ListEntries(const std::string& journalFilter = "", int limit = 200);
    Core::Result<int64_t> AddEntry(const Core::AccountingEntry& e, const std::string& username);
    Core::VoidResult ToggleReconciled(int64_t entryId, bool reconciled, const std::string& username);

    std::vector<Core::TrialBalanceRow> ComputeTrialBalance();
    Core::FinancialSummary ComputeFinancialSummary();
    bool IsJournalBalanced(double& outTotalDebit, double& outTotalCredit);

private:
    Data::Database& m_db;
};

} // namespace MyERP::Accounting
