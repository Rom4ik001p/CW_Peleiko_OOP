// ===========================================================
//   ЯДРО СИСТЕМЫ – единственный объект (паттерн «Одиночка», Singleton)
//   Хранит все данные в памяти и отвечает за их загрузку и сохранение.
// ===========================================================
#pragma once
#include <memory>
#include <string>
#include <vector>

#include "DataRepository.h"
#include "Deposits.h"
#include "TaxProfile.h"
#include "User.h"

using namespace std;

namespace finance {

class CalculatorSystem {
private:
    DataRepository<User>                users;
    DataRepository<TaxProfile>          taxProfiles;
    DataRepository<FinancialInstrument> deposits;

    CalculatorSystem();                                     // закрытый конструктор
    void seedDemoData();

public:
    CalculatorSystem(const CalculatorSystem&) = delete;     // копирование запрещено
    CalculatorSystem& operator=(const CalculatorSystem&) = delete;

    static CalculatorSystem& getInstance();

    bool load();             // false – файлов не было, созданы демонстрационные данные
    void save() const;

    DataRepository<User>& getUsers() { return users; }
    DataRepository<TaxProfile>& getTaxProfiles() { return taxProfiles; }
    DataRepository<FinancialInstrument>& getDeposits() { return deposits; }

    // --- пользователи ---
    shared_ptr<User> authenticate(const string& login, const string& password) const;
    shared_ptr<User> findUser(const string& login) const;
    bool isLoginFree(const string& login) const;
    shared_ptr<User> registerClient(const string& login, const string& password, const string& fullName);
    void removeUser(int userId, int currentUserId);
    string getFullName(const string& login) const;

    // --- вклады ---
    vector<shared_ptr<FinancialInstrument>> depositsOf(const shared_ptr<User>& user) const;  // клиент – свои, админ – все
    shared_ptr<FinancialInstrument> getDepositFor(int id, const shared_ptr<User>& user) const;
    int addDeposit(shared_ptr<FinancialInstrument> deposit);
    void removeDeposit(int id, const shared_ptr<User>& user);

    // Итоги по списку вкладов: параметры передаются по ссылке и заполняются функцией
    static void computeSummary(const vector<shared_ptr<FinancialInstrument>>& list,
                               double& invested, double& interest, double& tax, double& net);
};

} // namespace finance
