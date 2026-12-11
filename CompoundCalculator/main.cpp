// Курсовой проект по дисциплине «Объектно-ориентированное проектирование и программирование»
// Тема: «Разработка автоматизированной системы "Калькулятор сложных процентов с учётом налогов"»
// Выполнил: Пелейко Р. А., гр. 577901
//
// Консольное приложение: расчёт вкладов с простыми и сложными процентами, пополнением
// и налогом на процентный доход; роли «администратор» и «клиент»; данные в текстовых файлах.

#include <iostream>

#include "CalculatorSystem.h"
#include "ConsoleUtils.h"
#include "Exceptions.h"
#include "Menus.h"

using namespace std;
using namespace finance;            // собственное пространство имён программы

namespace finance {
namespace ui {

// ===========================================================
//   МЕНЮ АДМИНИСТРАТОРА
// ===========================================================
void menuAdmin(const shared_ptr<User>& user) {
    while (true) {
        printHeader();
        cout << "МЕНЮ АДМИНИСТРАТОРА (" << user->getFullName() << ")" << endl << endl;
        cout << "1.  Все вклады" << endl;
        cout << "2.  Добавить вклад клиенту" << endl;
        cout << "3.  Редактировать вклад" << endl;
        cout << "4.  Удалить вклад" << endl;
        cout << "5.  Пополнить вклад" << endl;
        cout << "6.  Подробный расчёт и график" << endl;
        cout << "7.  Поиск и фильтрация" << endl;
        cout << "8.  Сортировка" << endl;
        cout << "9.  Сравнение двух вкладов" << endl;
        cout << "10. Сводный отчёт (в файл)" << endl;
        cout << "11. Налоговые режимы" << endl;
        cout << "12. Управление пользователями" << endl;
        cout << "13. Быстрый расчёт" << endl;
        cout << "14. Сменить пароль" << endl;
        cout << "0.  Выход из учётной записи" << endl << endl;
        int choice = inputInt("Выберите пункт: ");
        if (choice == 0) return;
        runSafely([&]() {
            switch (choice) {
            case 1:  showDeposits(user);        break;
            case 2:  addDeposit(user);          break;
            case 3:  editDeposit(user);         break;
            case 4:  deleteDeposit(user);       break;
            case 5:  topUpDeposit(user);        break;
            case 6:  showDepositDetails(user);  break;
            case 7:  searchDeposits(user);      break;
            case 8:  sortDeposits(user);        break;
            case 9:  compareDeposits(user);     break;
            case 10: makeReport(user);          break;
            case 11: manageTaxProfiles();       break;
            case 12: manageUsers(user);         break;
            case 13: quickCalculation(user->getLogin()); break;
            case 14: changeOwnPassword(user);   break;
            default: cout << "Нет такого пункта." << endl; waitEnter();
            }
        });
        if (user->isBlocked() || !CalculatorSystem::getInstance().findUser(user->getLogin())) return;
    }
}

// ===========================================================
//   МЕНЮ КЛИЕНТА
// ===========================================================
void menuClient(const shared_ptr<User>& user) {
    while (true) {
        printHeader();
        cout << "МЕНЮ КЛИЕНТА (" << user->getFullName() << ")" << endl << endl;
        cout << "1.  Мои вклады" << endl;
        cout << "2.  Новый расчёт вклада" << endl;
        cout << "3.  Редактировать вклад" << endl;
        cout << "4.  Удалить вклад" << endl;
        cout << "5.  Пополнить вклад" << endl;
        cout << "6.  Подробный расчёт и график" << endl;
        cout << "7.  Поиск и фильтрация" << endl;
        cout << "8.  Сортировка" << endl;
        cout << "9.  Сравнение двух вкладов" << endl;
        cout << "10. Отчёт по моим вкладам (в файл)" << endl;
        cout << "11. Быстрый расчёт" << endl;
        cout << "12. Сменить пароль" << endl;
        cout << "0.  Выход из учётной записи" << endl << endl;
        int choice = inputInt("Выберите пункт: ");
        if (choice == 0) return;
        runSafely([&]() {
            switch (choice) {
            case 1:  showDeposits(user);        break;
            case 2:  addDeposit(user);          break;
            case 3:  editDeposit(user);         break;
            case 4:  deleteDeposit(user);       break;
            case 5:  topUpDeposit(user);        break;
            case 6:  showDepositDetails(user);  break;
            case 7:  searchDeposits(user);      break;
            case 8:  sortDeposits(user);        break;
            case 9:  compareDeposits(user);     break;
            case 10: makeReport(user);          break;
            case 11: quickCalculation(user->getLogin()); break;
            case 12: changeOwnPassword(user);   break;
            default: cout << "Нет такого пункта." << endl; waitEnter();
            }
        });
    }
}

// ===========================================================
//   ГЛАВНОЕ МЕНЮ (гость)
// ===========================================================
static void login() {
    CalculatorSystem& system = CalculatorSystem::getInstance();
    for (int attempt = 1; attempt <= 3; attempt++) {
        printHeader();
        cout << "ВХОД В СИСТЕМУ (попытка " << attempt << " из 3)" << endl << endl;
        string userLogin = inputString("Логин: ");
        string password = inputString("Пароль: ");
        try {
            shared_ptr<User> user = system.authenticate(userLogin, password);
            if (user->isAdmin()) menuAdmin(user);
            else menuClient(user);
            return;
        } catch (const AuthException& e) {
            cout << endl << "[!] " << e.what() << endl;
            waitEnter();
        }
    }
    cout << "Превышено число попыток входа." << endl;
    waitEnter();
}

static void registration() {
    printHeader();
    cout << "РЕГИСТРАЦИЯ КЛИЕНТА" << endl << endl;
    string userLogin = inputString("Логин (латиница, цифры, «_», 3–20 символов): ");
    User::validateLogin(userLogin);
    if (!CalculatorSystem::getInstance().isLoginFree(userLogin))
        throw ValidationException("Логин «" + userLogin + "» уже занят");
    string password = inputString("Пароль (не менее 6 символов): ");
    User::validatePassword(password);
    if (inputString("Повторите пароль: ") != password) throw ValidationException("Пароли не совпадают");
    string fullName = inputString("ФИО: ");
    shared_ptr<User> user = CalculatorSystem::getInstance().registerClient(userLogin, password, fullName);
    cout << endl << "Регистрация выполнена. Пароль сохранён в виде хеша." << endl;
    waitEnter();
    menuClient(user);
}

void mainMenu() {
    while (true) {
        printHeader();
        cout << "ГЛАВНОЕ МЕНЮ" << endl << endl;
        cout << "1. Вход" << endl;
        cout << "2. Регистрация" << endl;
        cout << "3. Быстрый расчёт без входа" << endl;
        cout << "0. Выход из программы" << endl << endl;
        int choice = inputInt("Выберите пункт: ", 0, 3);
        if (choice == 0) return;
        runSafely([&]() {
            if (choice == 1) login();
            if (choice == 2) registration();
            if (choice == 3) quickCalculation("гость");
        });
    }
}

} // namespace ui
} // namespace finance

int main() {
    ui::setupConsole();
    try {
        bool existed = CalculatorSystem::getInstance().load();
        if (!existed) {
            cout << "Первый запуск: созданы демонстрационные данные." << endl;
            cout << "Администратор: admin / admin123, клиенты: ivanov, petrova / client123" << endl;
            ui::waitEnter();
        }
    } catch (const FinanceException& e) {
        cout << "Не удалось загрузить данные: " << e.what() << endl;
        cout << "Исправьте или удалите файлы users.txt, taxes.txt, deposits.txt и запустите программу снова." << endl;
        ui::waitEnter();
        return 1;
    }
    ui::mainMenu();
    cout << "Работа программы завершена." << endl;
    return 0;
}
