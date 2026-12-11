// ===========================================================
//   МЕНЮ ПРОГРАММЫ
// ===========================================================
#pragma once
#include <functional>
#include <memory>
#include <vector>

#include "FinancialInstrument.h"
#include "TaxProfile.h"
#include "User.h"

using namespace std;

namespace finance {
namespace ui {

// --- операции с вкладами, общие для клиента и администратора (MenuCommon.cpp) ---
void runSafely(const function<void()>& action);           // перехват исключений программы
void printDepositsTable(const vector<shared_ptr<FinancialInstrument>>& list);
void showDeposits(const shared_ptr<User>& user);
void addDeposit(const shared_ptr<User>& user);
void editDeposit(const shared_ptr<User>& user);
void deleteDeposit(const shared_ptr<User>& user);
void topUpDeposit(const shared_ptr<User>& user);
void showDepositDetails(const shared_ptr<User>& user);
void searchDeposits(const shared_ptr<User>& user);
void sortDeposits(const shared_ptr<User>& user);
void compareDeposits(const shared_ptr<User>& user);
void makeReport(const shared_ptr<User>& user);
void quickCalculation(const string& login);
void changeOwnPassword(const shared_ptr<User>& user);

// --- операции администратора (AdminMenu.cpp) ---
void printTaxProfilesTable();
void manageTaxProfiles();
void manageUsers(const shared_ptr<User>& admin);

// --- уровни меню (main.cpp) ---
void menuAdmin(const shared_ptr<User>& user);
void menuClient(const shared_ptr<User>& user);
void mainMenu();

} // namespace ui
} // namespace finance
