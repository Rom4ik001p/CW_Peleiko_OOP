#include "Menus.h"

#include <cmath>

#include "CalculatorSystem.h"
#include "ConsoleUtils.h"
#include "Deposits.h"
#include "Exceptions.h"
#include "Report.h"

namespace finance {
namespace ui {

// Любая ошибка программы выводится сообщением, а не завершает её
void runSafely(const function<void()>& action) {
    try {
        action();
    } catch (const FileException& e) {
        cout << endl << "[!] Ошибка файла: " << e.what() << endl;
        waitEnter();
    } catch (const FinanceException& e) {
        cout << endl << "[!] " << e.what() << endl;
        waitEnter();
    }
}

// ===========================================================
//   ВЫВОД ТАБЛИЦЫ ВКЛАДОВ
// ===========================================================

void printDepositsTable(const vector<shared_ptr<FinancialInstrument>>& list) {
    cout << endl;
    printLine(105);
    cout << "ID  Клиент     Название             Вид              Сумма        Ставка  Срок  Налог        К выплате" << endl;
    printLine(105);
    for (const shared_ptr<FinancialInstrument>& d : list) {
        cell(d->getId(), 4);
        cell(d->getOwnerLogin(), 11);
        cell(d->getTitle().substr(0, 40), 21);
        cell(d->getTypeName(), 17);
        cell(money(d->getPrincipal()), 13);
        cell(percent(d->getRate()), 8);
        cell(d->getTermMonths(), 6);
        cell(money(d->tax()), 13);
        cout << money(d->netAmount()) << endl;        // полиморфные вызовы виртуальных функций
    }
    printLine(105);
    double invested, interest, tax, net;
    CalculatorSystem::computeSummary(list, invested, interest, tax, net);
    cout << "Вкладов: " << list.size() << "   внесено: " << money(invested) << "   налог: " << money(tax)
         << "   к выплате: " << money(net) << endl;
}

void showDeposits(const shared_ptr<User>& user) {
    printHeader();
    cout << (user->isAdmin() ? "ВСЕ ВКЛАДЫ" : "МОИ ВКЛАДЫ") << endl;
    printDepositsTable(CalculatorSystem::getInstance().depositsOf(user));
    waitEnter();
}

// ===========================================================
//   ВВОД ПАРАМЕТРОВ ВКЛАДА
// ===========================================================

// Выбор налогового режима из списка администратора или ввод своих значений
static TaxProfile inputTaxProfile() {
    CalculatorSystem& system = CalculatorSystem::getInstance();
    printTaxProfilesTable();
    cout << "0 – задать ставку налога вручную" << endl;
    while (true) {
        int choice = inputInt("Налоговый режим (ID): ", 0, 1000000);
        if (choice == 0) {
            double rate = inputDouble("Ставка налога на процентный доход, %: ", 0, 99.99);
            double deduction = inputDouble("Необлагаемая сумма дохода: ", 0);
            return TaxProfile("Свой режим", rate, deduction);
        }
        shared_ptr<TaxProfile> profile = system.getTaxProfiles().findById(choice);
        if (profile) return *profile;
        cout << "Ошибка! Налоговый режим с таким ID не найден." << endl;
    }
}

static int inputCapitalization() {
    cout << "Капитализация: 1 – ежегодно, 2 – раз в полгода, 4 – ежеквартально, 12 – ежемесячно" << endl;
    while (true) {
        int value = inputInt("Капитализаций в год: ");
        if (CompoundDeposit::isValidCapitalization(value)) return value;
        cout << "Ошибка! Допустимо 1, 2, 4 или 12." << endl;
    }
}

// Создаёт вклад выбранного вида по введённым данным.
// Шаблон функции: возвращает unique_ptr или shared_ptr – в зависимости от того, что нужно вызывающему
template <class Pointer>
static Pointer inputNewDeposit(const string& owner) {
    vector<string> names = DepositFactory::typeNames();
    for (size_t i = 0; i < names.size(); i++) cout << i + 1 << " – " << names[i] << endl;
    int type = inputInt("Вид вклада: ", 1, (int)names.size());
    string title = inputString("Название вклада: ");
    double principal = inputDouble("Первоначальная сумма: ", 0.01);
    double rate = inputDouble("Годовая ставка, %: ", 0, 100);
    int months = inputInt("Срок, месяцев: ", 1, 600);
    int perYear = type >= 2 ? inputCapitalization() : 12;
    double addition = type == 3 ? inputDouble("Ежемесячное пополнение: ", 0) : 0;
    TaxProfile tax = inputTaxProfile();

    switch (type) {
    case 1:  return Pointer(new SimpleDeposit(owner, title, principal, rate, months, tax));
    case 2:  return Pointer(new CompoundDeposit(owner, title, principal, rate, months, tax, perYear));
    default: return Pointer(new ReplenishableDeposit(owner, title, principal, rate, months, tax, perYear, addition));
    }
}

// ===========================================================
//   ДОБАВЛЕНИЕ, РЕДАКТИРОВАНИЕ, УДАЛЕНИЕ
// ===========================================================

void addDeposit(const shared_ptr<User>& user) {
    CalculatorSystem& system = CalculatorSystem::getInstance();
    printHeader();
    cout << "НОВЫЙ РАСЧЁТ ВКЛАДА" << endl << endl;
    string owner = user->getLogin();
    if (user->isAdmin()) {
        owner = inputString("Логин клиента: ");
        shared_ptr<User> client = system.findUser(owner);
        if (!client) throw ValidationException("Пользователь «" + owner + "» не найден");
    }
    shared_ptr<FinancialInstrument> deposit = inputNewDeposit<shared_ptr<FinancialInstrument>>(owner);
    int id = system.addDeposit(deposit);
    cout << endl << "Вклад добавлен, ID = " << id << "." << endl;
    printDetailedAnalysis(cout, *deposit);
    waitEnter();
}

static int inputDepositId(const shared_ptr<User>& user, const string& prompt) {
    printDepositsTable(CalculatorSystem::getInstance().depositsOf(user));
    return inputInt(prompt);
}

// Пустой ввод – оставить старое значение
static double optionalDouble(const string& prompt, double current, double minValue, double maxValue) {
    while (true) {
        string text = inputOptional(prompt + " [" + money(current) + "]: ");
        if (text.empty()) return current;
        for (char& c : text) if (c == ',') c = '.';
        try {
            size_t pos = 0;
            double value = stod(text, &pos);
            if (pos == text.size() && value >= minValue && value <= maxValue) return value;
        } catch (const exception&) {
        }
        cout << "Ошибка! Введите число от " << minValue << " до " << maxValue << " или нажмите Enter." << endl;
    }
}

void editDeposit(const shared_ptr<User>& user) {
    CalculatorSystem& system = CalculatorSystem::getInstance();
    printHeader();
    cout << "РЕДАКТИРОВАНИЕ ВКЛАДА" << endl;
    int id = inputDepositId(user, "ID вклада: ");
    shared_ptr<FinancialInstrument> deposit = system.getDepositFor(id, user);

    cout << endl << "Enter – оставить значение без изменений." << endl;
    string title = inputOptional("Название [" + deposit->getTitle() + "]: ");
    double principal = optionalDouble("Первоначальная сумма", deposit->getPrincipal(), 0.01, 1e12);
    double rate = optionalDouble("Годовая ставка, %", deposit->getRate(), 0, 100);
    double months = optionalDouble("Срок, месяцев", deposit->getTermMonths(), 1, 600);
    if (fabs(months - floor(months)) > 1e-9) throw ValidationException("Срок должен быть целым числом месяцев");

    // dynamic_cast – доступ к полям, которые есть только у наследников
    CompoundDeposit* compound = dynamic_cast<CompoundDeposit*>(deposit.get());
    int perYear = 12;
    if (compound) {
        perYear = compound->getCapitalizations();
        string text = inputOptional("Капитализаций в год (1, 2, 4, 12) [" + to_string(perYear) + "]: ");
        if (!text.empty()) {
            int value = 0;
            try { value = stoi(text); } catch (const exception&) {}
            if (!CompoundDeposit::isValidCapitalization(value))
                throw ValidationException("Капитализация возможна 1, 2, 4 или 12 раз в год");
            perYear = value;
        }
    }
    ReplenishableDeposit* replenishable = dynamic_cast<ReplenishableDeposit*>(deposit.get());
    double addition = 0;
    if (replenishable)
        addition = optionalDouble("Ежемесячное пополнение", replenishable->getMonthlyAddition(), 0, 1e10);
    TaxProfile tax = deposit->getTaxProfile();
    if (inputYesNo("Изменить налоговый режим?")) tax = inputTaxProfile();

    // все значения уже проверены при вводе, поэтому вклад меняется целиком или не меняется вовсе
    if (!title.empty()) deposit->setTitle(title);       // setTitle проверяет длину – первым
    deposit->setPrincipal(principal);
    deposit->setRate(rate);
    deposit->setTermMonths((int)months);
    deposit->setTaxProfile(tax);
    if (compound) compound->setCapitalizations(perYear);
    if (replenishable) replenishable->setMonthlyAddition(addition);
    system.save();
    cout << endl << "Изменения сохранены." << endl;
    printDetailedAnalysis(cout, *deposit);
    waitEnter();
}

void deleteDeposit(const shared_ptr<User>& user) {
    CalculatorSystem& system = CalculatorSystem::getInstance();
    printHeader();
    cout << "УДАЛЕНИЕ ВКЛАДА" << endl;
    int id = inputDepositId(user, "ID вклада: ");
    shared_ptr<FinancialInstrument> deposit = system.getDepositFor(id, user);
    if (!inputYesNo("Удалить вклад «" + deposit->getTitle() + "»?")) return;
    system.removeDeposit(id, user);
    cout << "Вклад удалён." << endl;
    waitEnter();
}

void topUpDeposit(const shared_ptr<User>& user) {
    CalculatorSystem& system = CalculatorSystem::getInstance();
    printHeader();
    cout << "УВЕЛИЧЕНИЕ ПЕРВОНАЧАЛЬНОЙ СУММЫ" << endl;
    int id = inputDepositId(user, "ID вклада: ");
    shared_ptr<FinancialInstrument> deposit = system.getDepositFor(id, user);
    double before = deposit->netAmount();
    *deposit += inputDouble("Сумма пополнения: ", 0.01);      // перегруженный оператор +=
    system.save();
    cout << "Новая сумма вклада: " << money(deposit->getPrincipal()) << endl;
    cout << "К выплате было " << money(before) << ", стало " << money(deposit->netAmount()) << endl;
    waitEnter();
}

// ===========================================================
//   ПОДРОБНЫЙ РАСЧЁТ И ГРАФИК
// ===========================================================

static void printSchedule(const FinancialInstrument& deposit, int step) {
    cout << endl;
    printLine();
    cout << "Месяц  Внесено           На счёте          Проценты          Налог при закрытии" << endl;
    printLine();
    for (const ScheduleRow& row : deposit.schedule(step)) {
        cell(row.month, 7);
        cell(money(row.invested), 18);
        cell(money(row.balance), 18);
        cell(money(row.interest), 18);
        cout << money(row.tax) << endl;
    }
    printLine();
}

void showDepositDetails(const shared_ptr<User>& user) {
    CalculatorSystem& system = CalculatorSystem::getInstance();
    printHeader();
    cout << "ПОДРОБНЫЙ РАСЧЁТ ВКЛАДА" << endl;
    int id = inputDepositId(user, "ID вклада: ");
    shared_ptr<FinancialInstrument> deposit = system.getDepositFor(id, user);
    cout << endl;
    printDetailedAnalysis(cout, *deposit);
    cout << endl << "График начислений: 1 – по месяцам, 2 – по годам, 0 – не показывать" << endl;
    int mode = inputInt("Выбор: ", 0, 2);
    if (mode != 0) printSchedule(*deposit, mode == 1 ? 1 : 12);
    waitEnter();
}

// ===========================================================
//   ПОИСК, ФИЛЬТРАЦИЯ, СОРТИРОВКА
// ===========================================================

void searchDeposits(const shared_ptr<User>& user) {
    CalculatorSystem& system = CalculatorSystem::getInstance();
    printHeader();
    cout << "ПОИСК И ФИЛЬТРАЦИЯ" << endl << endl;
    cout << "1. Поиск по названию вклада или клиенту" << endl;
    cout << "2. Фильтр по виду вклада" << endl;
    cout << "3. Фильтр по годовой ставке (от – до)" << endl;
    cout << "4. Фильтр по сумме к выплате (от – до)" << endl;
    cout << "5. Фильтр по сроку (от – до месяцев)" << endl;
    cout << "0. Назад" << endl << endl;
    int choice = inputInt("Выбор: ", 0, 5);
    if (choice == 0) return;

    // лямбда-условие передаётся в шаблонный метод findIf
    vector<shared_ptr<FinancialInstrument>> mine = system.depositsOf(user);
    function<bool(const FinancialInstrument&)> condition;
    if (choice == 1) {
        string text = inputString("Строка поиска: ");
        condition = [&system, text](const FinancialInstrument& d) {
            return contains(d.getTitle(), text) || contains(d.getOwnerLogin(), text)
                || contains(system.getFullName(d.getOwnerLogin()), text);
        };
    } else if (choice == 2) {
        vector<string> names = DepositFactory::typeNames();
        for (size_t i = 0; i < names.size(); i++) cout << i + 1 << " – " << names[i] << endl;
        int type = inputInt("Вид: ", 1, (int)names.size());
        condition = [type](const FinancialInstrument& d) { return d.getTypeCode() == type; };
    } else {
        double from = inputDouble("От: ", 0);
        double to = inputDouble("До: ", from);
        if (choice == 3) condition = [=](const FinancialInstrument& d) { return d.getRate() >= from && d.getRate() <= to; };
        if (choice == 4) condition = [=](const FinancialInstrument& d) { return d.netAmount() >= from && d.netAmount() <= to; };
        if (choice == 5) condition = [=](const FinancialInstrument& d) { return d.getTermMonths() >= from && d.getTermMonths() <= to; };
    }
    vector<shared_ptr<FinancialInstrument>> found;
    for (const shared_ptr<FinancialInstrument>& d : mine)
        if (condition(*d)) found.push_back(d);
    if (found.empty()) cout << endl << "Ничего не найдено." << endl;
    else printDepositsTable(found);
    waitEnter();
}

void sortDeposits(const shared_ptr<User>& user) {
    CalculatorSystem& system = CalculatorSystem::getInstance();
    printHeader();
    cout << "СОРТИРОВКА" << endl << endl;
    cout << "1. По сумме к выплате (по убыванию)" << endl;
    cout << "2. По годовой ставке (по убыванию)" << endl;
    cout << "3. По сроку (по возрастанию)" << endl;
    cout << "4. По первоначальной сумме (по убыванию)" << endl;
    cout << "5. По доходности после налога (по убыванию)" << endl;
    cout << "6. По клиенту и названию" << endl;
    cout << "0. Назад" << endl << endl;
    int choice = inputInt("Выбор: ", 0, 6);
    if (choice == 0) return;

    vector<shared_ptr<FinancialInstrument>> sorted;
    DataRepository<FinancialInstrument>& repo = system.getDeposits();
    switch (choice) {
    case 1: sorted = repo.sortedBy([](const FinancialInstrument& a, const FinancialInstrument& b) { return b < a; }); break;
    case 2: sorted = repo.sortedBy([](const FinancialInstrument& a, const FinancialInstrument& b) { return a.getRate() > b.getRate(); }); break;
    case 3: sorted = repo.sortedBy([](const FinancialInstrument& a, const FinancialInstrument& b) { return a.getTermMonths() < b.getTermMonths(); }); break;
    case 4: sorted = repo.sortedBy([](const FinancialInstrument& a, const FinancialInstrument& b) { return a.getPrincipal() > b.getPrincipal(); }); break;
    case 5: sorted = repo.sortedBy([](const FinancialInstrument& a, const FinancialInstrument& b) { return a.effectiveYield() > b.effectiveYield(); }); break;
    default: sorted = repo.sortedBy([](const FinancialInstrument& a, const FinancialInstrument& b) {
                 if (a.getOwnerLogin() != b.getOwnerLogin()) return a.getOwnerLogin() < b.getOwnerLogin();
                 return toLower(a.getTitle()) < toLower(b.getTitle());
             });
    }
    vector<shared_ptr<FinancialInstrument>> visible;
    for (const shared_ptr<FinancialInstrument>& d : sorted)
        if (user->isAdmin() || d->getOwnerLogin() == user->getLogin()) visible.push_back(d);
    printDepositsTable(visible);
    waitEnter();
}

// Сравнение двух вкладов: перегруженные операторы <, == и +
void compareDeposits(const shared_ptr<User>& user) {
    CalculatorSystem& system = CalculatorSystem::getInstance();
    printHeader();
    cout << "СРАВНЕНИЕ ДВУХ ВКЛАДОВ" << endl;
    printDepositsTable(system.depositsOf(user));
    shared_ptr<FinancialInstrument> a = system.getDepositFor(inputInt("ID первого вклада: "), user);
    shared_ptr<FinancialInstrument> b = system.getDepositFor(inputInt("ID второго вклада: "), user);
    if (a == b) throw ValidationException("Выберите два разных вклада");

    cout << endl;
    printLine();
    cout << "Показатель                ";
    cell("№" + to_string(a->getId()) + " " + a->getTitle(), 30);
    cout << "№" << b->getId() << " " << b->getTitle() << endl;
    printLine();
    auto row = [](const string& name, const string& x, const string& y) {
        cell(name, 26); cell(x, 30); cout << y << endl;
    };
    row("Вид", a->getTypeName(), b->getTypeName());
    row("Внесено", money(a->investedAmount()), money(b->investedAmount()));
    row("Проценты", money(a->interest()), money(b->interest()));
    row("Налог", money(a->tax()), money(b->tax()));
    row("К выплате", money(a->netAmount()), money(b->netAmount()));
    row("Доходность после налога", percent(a->effectiveYield()), percent(b->effectiveYield()));
    printLine();
    if (*a == *b) cout << "Условия вкладов совпадают." << endl;
    else if (*b < *a) cout << "Выгоднее вклад №" << a->getId() << " на " << money(a->netAmount() - b->netAmount()) << endl;
    else if (*a < *b) cout << "Выгоднее вклад №" << b->getId() << " на " << money(b->netAmount() - a->netAmount()) << endl;
    else cout << "Вклады дают одинаковую сумму к выплате." << endl;
    cout << "Вместе к выплате: " << money(*a + *b) << endl;          // перегруженный оператор +
    waitEnter();
}

// ===========================================================
//   ОТЧЁТ (РЕАЛИЗАЦИЯ ЗАКАЗА)
// ===========================================================

void makeReport(const shared_ptr<User>& user) {
    CalculatorSystem& system = CalculatorSystem::getInstance();
    printHeader();
    cout << "ФОРМИРОВАНИЕ ОТЧЁТА" << endl << endl;
    vector<shared_ptr<FinancialInstrument>> list = system.depositsOf(user);
    if (user->isAdmin()) {
        string login = inputOptional("Логин клиента (Enter – по всем клиентам): ");
        if (!login.empty()) {
            if (!system.findUser(login)) throw ValidationException("Пользователь «" + login + "» не найден");
            list = system.getDeposits().findIf([&](const FinancialInstrument& d) { return d.getOwnerLogin() == login; });
        }
    }
    bool withSchedule = inputYesNo("Добавить в отчёт график по годам?");
    Report report(user->isAdmin() ? "СВОДНЫЙ ОТЧЁТ ПО ВКЛАДАМ И НАЛОГАМ" : "ОТЧЁТ ПО МОИМ ВКЛАДАМ",
                  user->getLogin(), withSchedule);
    for (const shared_ptr<FinancialInstrument>& d : list) report.add(d);
    if (report.isEmpty()) throw ValidationException("Нет вкладов для отчёта");

    cout << endl << report;                                    // перегруженный operator<<
    string fileName = report.saveToFile();
    cout << endl << "Отчёт сохранён в файл " << fileName << endl;
    waitEnter();
}

// ===========================================================
//   БЫСТРЫЙ РАСЧЁТ БЕЗ СОХРАНЕНИЯ (unique_ptr)
// ===========================================================

void quickCalculation(const string& login) {
    printHeader();
    cout << "БЫСТРЫЙ РАСЧЁТ (без сохранения)" << endl << endl;
    // объект существует только внутри функции – владелец один, поэтому unique_ptr
    unique_ptr<FinancialInstrument> deposit = inputNewDeposit<unique_ptr<FinancialInstrument>>(login);
    cout << endl;
    printDetailedAnalysis(cout, *deposit);
    int years = deposit->getTermMonths() / 12 + 1;
    cout << endl << "Если продлить вклад на тех же условиях до " << years * 12 << " мес.: "
         << money(deposit->grossAmount(years * 12)) << " на счёте" << endl;       // перегрузка grossAmount(int)
    if (inputYesNo("Показать график по месяцам?")) printSchedule(*deposit, 1);
    waitEnter();
}

void changeOwnPassword(const shared_ptr<User>& user) {
    printHeader();
    cout << "СМЕНА ПАРОЛЯ" << endl << endl;
    string oldPassword = inputString("Текущий пароль: ");
    if (!user->checkPassword(oldPassword)) throw AuthException("Текущий пароль введён неверно");
    string newPassword = inputString("Новый пароль (не менее 6 символов): ");
    string repeat = inputString("Повторите новый пароль: ");
    if (newPassword != repeat) throw ValidationException("Пароли не совпадают");
    user->setPassword(newPassword);
    CalculatorSystem::getInstance().save();
    cout << "Пароль изменён." << endl;
    waitEnter();
}

} // namespace ui
} // namespace finance
