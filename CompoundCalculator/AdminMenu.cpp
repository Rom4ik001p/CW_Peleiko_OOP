#include "Menus.h"

#include "CalculatorSystem.h"
#include "ConsoleUtils.h"
#include "Exceptions.h"

namespace finance {
namespace ui {

// ===========================================================
//   НАЛОГОВЫЕ РЕЖИМЫ
// ===========================================================

void printTaxProfilesTable() {
    cout << endl;
    printLine();
    cout << "ID  Название                       Ставка    Необлагаемая сумма" << endl;
    printLine();
    for (const shared_ptr<TaxProfile>& t : CalculatorSystem::getInstance().getTaxProfiles().getAll()) {
        cell(t->getId(), 4);
        cell(t->getName(), 31);
        cell(percent(t->getRate()), 10);
        cout << money(t->getDeduction()) << endl;
    }
    printLine();
}

void manageTaxProfiles() {
    CalculatorSystem& system = CalculatorSystem::getInstance();
    DataRepository<TaxProfile>& profiles = system.getTaxProfiles();
    while (true) {
        printHeader();
        cout << "НАЛОГОВЫЕ РЕЖИМЫ" << endl;
        printTaxProfilesTable();
        cout << "1. Добавить   2. Изменить   3. Удалить   0. Назад" << endl;
        int choice = inputInt("Выбор: ", 0, 3);
        if (choice == 0) return;
        runSafely([&]() {
            if (choice == 1) {
                string name = inputString("Название: ");
                double rate = inputDouble("Ставка налога, %: ", 0, 99.99);
                double deduction = inputDouble("Необлагаемая сумма дохода: ", 0);
                profiles.add(make_shared<TaxProfile>(name, rate, deduction));
            } else if (choice == 2) {
                shared_ptr<TaxProfile> profile = profiles.getById(inputInt("ID режима: "));
                string name = inputOptional("Название [" + profile->getName() + "]: ");
                if (!name.empty()) profile->setName(name);
                profile->setRate(inputDouble("Ставка налога, %: ", 0, 99.99));
                profile->setDeduction(inputDouble("Необлагаемая сумма дохода: ", 0));
                cout << "Уже созданные вклады сохраняют прежние условия налогообложения." << endl;
                waitEnter();
            } else {
                int id = inputInt("ID режима: ");
                profiles.getById(id);
                if (profiles.size() == 1) throw ValidationException("Должен остаться хотя бы один налоговый режим");
                profiles.remove(id);
            }
            system.save();
        });
    }
}

// ===========================================================
//   ПОЛЬЗОВАТЕЛИ
// ===========================================================

static void printUsersTable() {
    CalculatorSystem& system = CalculatorSystem::getInstance();
    cout << endl;
    printLine();
    cout << "ID  Логин        ФИО                              Роль            Вкладов  Состояние" << endl;
    printLine();
    for (const shared_ptr<User>& u : system.getUsers().getAll()) {
        cell(u->getId(), 4);
        cell(u->getLogin(), 13);
        cell(u->getFullName(), 33);
        cell(u->getRoleName(), 16);
        cell(system.getDeposits().countIf([&](const FinancialInstrument& d) {
                 return d.getOwnerLogin() == u->getLogin();
             }), 9);
        cout << (u->isBlocked() ? "заблокирован" : "активен") << endl;
    }
    printLine();
}

void manageUsers(const shared_ptr<User>& admin) {
    CalculatorSystem& system = CalculatorSystem::getInstance();
    DataRepository<User>& users = system.getUsers();
    while (true) {
        printHeader();
        cout << "УПРАВЛЕНИЕ ПОЛЬЗОВАТЕЛЯМИ" << endl;
        printUsersTable();
        cout << "1. Добавить пользователя" << endl;
        cout << "2. Заблокировать / разблокировать" << endl;
        cout << "3. Сменить роль" << endl;
        cout << "4. Сбросить пароль" << endl;
        cout << "5. Удалить пользователя (вместе с его вкладами)" << endl;
        cout << "0. Назад" << endl;
        int choice = inputInt("Выбор: ", 0, 5);
        if (choice == 0) return;
        runSafely([&]() {
            if (choice == 1) {
                string login = inputString("Логин: ");
                User::validateLogin(login);
                if (!system.isLoginFree(login)) throw ValidationException("Логин «" + login + "» уже занят");
                string password = inputString("Пароль: ");
                string fullName = inputString("ФИО: ");
                Role role = inputInt("Роль (1 – администратор, 2 – клиент): ", 1, 2) == 1 ? ROLE_ADMIN : ROLE_CLIENT;
                users.add(make_shared<User>(login, password, fullName, role));
                system.save();
                return;
            }
            int id = inputInt("ID пользователя: ");
            shared_ptr<User> user = users.getById(id);
            if (choice == 5) {
                if (!inputYesNo("Удалить «" + user->getLogin() + "» и все его вклады?")) return;
                system.removeUser(id, admin->getId());
                return;
            }
            if (user->getId() == admin->getId())
                throw ValidationException("Эту операцию нельзя выполнить над собственной учётной записью");
            if (choice == 2) user->setBlocked(!user->isBlocked());
            if (choice == 3) user->setRole(user->isAdmin() ? ROLE_CLIENT : ROLE_ADMIN);
            if (choice == 4) user->setPassword(inputString("Новый пароль: "));
            system.save();
        });
    }
}

} // namespace ui
} // namespace finance
