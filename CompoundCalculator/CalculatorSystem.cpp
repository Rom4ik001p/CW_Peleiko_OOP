#include "CalculatorSystem.h"

#include "Exceptions.h"

namespace finance {

CalculatorSystem::CalculatorSystem()
    : users("users.txt", "Пользователь"),
      taxProfiles("taxes.txt", "Налоговый режим"),
      deposits("deposits.txt", "Вклад") {}

// Единственный экземпляр создаётся при первом вызове (потокобезопасно в C++11)
CalculatorSystem& CalculatorSystem::getInstance() {
    static CalculatorSystem instance;
    return instance;
}

// ===========================================================
//   ЗАГРУЗКА И СОХРАНЕНИЕ
// ===========================================================

bool CalculatorSystem::load() {
    bool hasUsers = users.load();
    taxProfiles.load();
    // перед каждым вкладом в файле записан код вида – по нему фабрика создаёт объект
    deposits.load([](istream& in) {
        string code;
        getline(in, code);
        if (!code.empty() && code.back() == '\r') code.pop_back();
        int type = 0;
        try {
            type = stoi(code);
        } catch (const exception&) {
            throw ValidationException("неверный код вида вклада «" + code + "»");
        }
        return DepositFactory::create(type);
    });

    if (!hasUsers || users.isEmpty()) {
        users.clear();
        taxProfiles.clear();
        deposits.clear();
        seedDemoData();
        save();
        return false;
    }
    return true;
}

void CalculatorSystem::save() const {
    users.save();
    taxProfiles.save();
    deposits.save([](ostream& out, const FinancialInstrument& deposit) {
        out << deposit.getTypeCode() << endl;
    });
}

// ===========================================================
//   ПОЛЬЗОВАТЕЛИ
// ===========================================================

shared_ptr<User> CalculatorSystem::authenticate(const string& login, const string& password) const {
    shared_ptr<User> user = findUser(login);
    if (!user || !user->checkPassword(password)) throw AuthException("Неверный логин или пароль");
    if (user->isBlocked()) throw AuthException("Учётная запись заблокирована администратором");
    return user;
}

shared_ptr<User> CalculatorSystem::findUser(const string& login) const {
    vector<shared_ptr<User>> found = users.findIf([&](const User& u) { return u.getLogin() == login; });
    return found.empty() ? nullptr : found.front();
}

bool CalculatorSystem::isLoginFree(const string& login) const {
    return findUser(login) == nullptr;
}

shared_ptr<User> CalculatorSystem::registerClient(const string& login, const string& password,
                                                  const string& fullName) {
    if (!isLoginFree(login)) throw ValidationException("Логин «" + login + "» уже занят");
    shared_ptr<User> user = make_shared<User>(login, password, fullName, ROLE_CLIENT);
    users.add(user);
    save();
    return user;
}

void CalculatorSystem::removeUser(int userId, int currentUserId) {
    shared_ptr<User> user = users.getById(userId);
    if (userId == currentUserId) throw ValidationException("Нельзя удалить собственную учётную запись");
    if (user->isAdmin() && users.countIf([](const User& u) { return u.isAdmin(); }) == 1)
        throw ValidationException("Нельзя удалить единственного администратора");
    // вместе с клиентом удаляются его расчёты
    for (const shared_ptr<FinancialInstrument>& d :
         deposits.findIf([&](const FinancialInstrument& f) { return f.getOwnerLogin() == user->getLogin(); }))
        deposits.remove(d->getId());
    users.remove(userId);
    save();
}

string CalculatorSystem::getFullName(const string& login) const {
    shared_ptr<User> user = findUser(login);
    return user ? user->getFullName() : login;
}

// ===========================================================
//   ВКЛАДЫ
// ===========================================================

vector<shared_ptr<FinancialInstrument>> CalculatorSystem::depositsOf(const shared_ptr<User>& user) const {
    if (user->isAdmin()) return deposits.getAll();
    return deposits.findIf([&](const FinancialInstrument& d) { return d.getOwnerLogin() == user->getLogin(); });
}

// Клиент может обращаться только к своим вкладам
shared_ptr<FinancialInstrument> CalculatorSystem::getDepositFor(int id, const shared_ptr<User>& user) const {
    shared_ptr<FinancialInstrument> deposit = deposits.getById(id);
    if (!user->isAdmin() && deposit->getOwnerLogin() != user->getLogin())
        throw NotFoundException("Вклад", id);          // чужой вклад для клиента «не существует»
    return deposit;
}

int CalculatorSystem::addDeposit(shared_ptr<FinancialInstrument> deposit) {
    if (!findUser(deposit->getOwnerLogin()))
        throw ValidationException("Пользователь «" + deposit->getOwnerLogin() + "» не найден");
    int id = deposits.add(deposit);
    save();
    return id;
}

void CalculatorSystem::removeDeposit(int id, const shared_ptr<User>& user) {
    getDepositFor(id, user);
    deposits.remove(id);
    save();
}

void CalculatorSystem::computeSummary(const vector<shared_ptr<FinancialInstrument>>& list,
                                      double& invested, double& interest, double& tax, double& net) {
    invested = interest = tax = net = 0;
    for (const shared_ptr<FinancialInstrument>& d : list) {
        invested += d->investedAmount();
        interest += d->interest();
        tax += d->tax();
        net += d->netAmount();
    }
}

// ===========================================================
//   ДЕМОНСТРАЦИОННЫЕ ДАННЫЕ (первый запуск)
// ===========================================================

void CalculatorSystem::seedDemoData() {
    users.add(make_shared<User>("admin", "admin123", "Пелейко Роман Андреевич", ROLE_ADMIN));
    users.add(make_shared<User>("ivanov", "client123", "Иванов Иван Иванович", ROLE_CLIENT));
    users.add(make_shared<User>("petrova", "client123", "Петрова Анна Сергеевна", ROLE_CLIENT));

    TaxProfile noTax("Без налога", 0, 0);
    TaxProfile tax13("Ставка 13 %", 13, 0);
    TaxProfile tax15("Ставка 15 % с вычетом", 15, 500);
    taxProfiles.add(make_shared<TaxProfile>(noTax));
    taxProfiles.add(make_shared<TaxProfile>(tax13));
    taxProfiles.add(make_shared<TaxProfile>(tax15));

    deposits.add(make_shared<SimpleDeposit>("ivanov", "Классический", 5000, 12, 12, tax13));
    deposits.add(make_shared<CompoundDeposit>("ivanov", "Капитал на 3 года", 10000, 14.5, 36, tax13, 12));
    deposits.add(make_shared<ReplenishableDeposit>("ivanov", "Накопительный", 2000, 11, 24, tax15, 4, 200));
    deposits.add(make_shared<CompoundDeposit>("petrova", "Пенсионный", 25000, 10, 60, noTax, 4));
    deposits.add(make_shared<ReplenishableDeposit>("petrova", "Копилка", 500, 9.5, 18, tax13, 12, 100));
}

} // namespace finance
