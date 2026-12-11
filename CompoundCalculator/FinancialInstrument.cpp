#include "FinancialInstrument.h"

#include <cmath>
#include <cstring>

#include "ConsoleUtils.h"
#include "Exceptions.h"

namespace finance {

// ===========================================================
//   КОНСТРУКТОРЫ, КОПИРОВАНИЕ, ДЕСТРУКТОР
// ===========================================================

FinancialInstrument::FinancialInstrument()
    : title(nullptr), principal(1000), annualRate(10), termMonths(12) {
    copyTitle("Без названия");
}

FinancialInstrument::FinancialInstrument(const string& owner, const string& titleText,
                                         double principal, double rate, int months, const TaxProfile& tax)
    : ownerLogin(owner), title(nullptr), principal(0), annualRate(0), termMonths(1), taxProfile(tax) {
    copyTitle("Без названия");
    setTitle(titleText);
    setPrincipal(principal);
    setRate(rate);
    setTermMonths(months);
}

FinancialInstrument::FinancialInstrument(const FinancialInstrument& other)
    : Entity(other), ownerLogin(other.ownerLogin), title(nullptr), principal(other.principal),
      annualRate(other.annualRate), termMonths(other.termMonths), taxProfile(other.taxProfile) {
    copyTitle(other.title);
}

FinancialInstrument& FinancialInstrument::operator=(const FinancialInstrument& other) {
    if (this != &other) {
        id = other.id;
        ownerLogin = other.ownerLogin;
        principal = other.principal;
        annualRate = other.annualRate;
        termMonths = other.termMonths;
        taxProfile = other.taxProfile;
        copyTitle(other.title);
    }
    return *this;
}

FinancialInstrument::~FinancialInstrument() {
    delete[] title;                        // освобождение динамической памяти
}

void FinancialInstrument::copyTitle(const char* text) {
    size_t length = strlen(text) + 1;
    char* copy = new char[length];
    memcpy(copy, text, length);            // переносимо: работает и в MSVC, и в clang/gcc
    delete[] title;
    title = copy;
}

// ===========================================================
//   УСТАНОВКА ПОЛЕЙ С ПРОВЕРКОЙ
// ===========================================================

void FinancialInstrument::setTitle(const string& text) {
    if (text.empty()) throw ValidationException("Название вклада не может быть пустым");
    if (ui::textLength(text) > 40) throw ValidationException("Название вклада – не более 40 символов");
    copyTitle(text.c_str());
}

void FinancialInstrument::setPrincipal(double value) {
    if (value <= 0 || value > 1e12) throw ValidationException("Сумма вклада должна быть больше 0");
    principal = value;
}

void FinancialInstrument::setRate(double value) {
    if (value < 0 || value > 100) throw ValidationException("Годовая ставка должна быть от 0 до 100 %");
    annualRate = value;
}

void FinancialInstrument::setTermMonths(int months) {
    if (months < 1 || months > MAX_TERM)
        throw ValidationException("Срок вклада должен быть от 1 до " + to_string(MAX_TERM) + " месяцев");
    termMonths = months;
}

// ===========================================================
//   РАСЧЁТЫ
// ===========================================================

double FinancialInstrument::investedAmount(int) const {
    return principal;                      // без пополнений – только первоначальная сумма
}

string FinancialInstrument::describeConditions() const {
    return ui::percent(annualRate) + " годовых, " + to_string(termMonths) + " мес.";
}

double FinancialInstrument::interest() const {
    return grossAmount() - investedAmount();      // полиморфные вызовы
}

double FinancialInstrument::tax() const {
    return taxProfile.taxFor(interest());
}

double FinancialInstrument::netAmount() const {
    return grossAmount() - tax();
}

double FinancialInstrument::netProfit() const {
    return interest() - tax();
}

// Чистый доход в пересчёте на год относительно внесённых средств
double FinancialInstrument::effectiveYield() const {
    double invested = investedAmount();
    if (invested <= 0) return 0;
    return netProfit() / invested * 12.0 / termMonths * 100.0;
}

vector<ScheduleRow> FinancialInstrument::schedule(int stepMonths) const {
    if (stepMonths < 1) throw ValidationException("Шаг графика должен быть не меньше месяца");
    vector<ScheduleRow> rows;
    for (int month = stepMonths; ; month += stepMonths) {
        if (month > termMonths) month = termMonths;       // последняя строка – конец срока
        ScheduleRow row;
        row.month = month;
        row.invested = investedAmount(month);
        row.balance = grossAmount(month);
        row.interest = row.balance - row.invested;
        row.tax = taxProfile.taxFor(row.interest);
        rows.push_back(row);
        if (month == termMonths) break;
    }
    return rows;
}

// ===========================================================
//   ОПЕРАТОРЫ
// ===========================================================

bool FinancialInstrument::operator<(const FinancialInstrument& other) const {
    return netAmount() < other.netAmount();
}

bool FinancialInstrument::operator==(const FinancialInstrument& other) const {
    return getTypeCode() == other.getTypeCode() && fabs(principal - other.principal) < 0.005
        && fabs(annualRate - other.annualRate) < 1e-9 && termMonths == other.termMonths;
}

FinancialInstrument& FinancialInstrument::operator+=(double amount) {
    if (amount <= 0) throw ValidationException("Сумма пополнения должна быть больше 0");
    setPrincipal(principal + amount);
    return *this;
}

// Суммарная выплата по двум вкладам после налога
double operator+(const FinancialInstrument& a, const FinancialInstrument& b) {
    return a.netAmount() + b.netAmount();
}

void printDetailedAnalysis(ostream& out, const FinancialInstrument& d) {
    out << "Вклад №" << d.id << " «" << d.title << "» – " << d.getTypeName() << endl;
    out << "  Владелец:                " << d.ownerLogin << endl;
    out << "  Условия:                 " << d.describeConditions() << endl;
    out << "  Первоначальная сумма:    " << ui::money(d.principal) << endl;
    out << "  Всего внесено:           " << ui::money(d.investedAmount()) << endl;
    out << "  Сумма в конце срока:     " << ui::money(d.grossAmount()) << endl;
    out << "  Начислено процентов:     " << ui::money(d.interest()) << endl;
    out << "  Налоговый режим:         " << d.taxProfile.getName() << " (ставка "
        << ui::percent(d.taxProfile.getRate()) << ", не облагается " << ui::money(d.taxProfile.getDeduction()) << ")" << endl;
    out << "  Налог:                   " << ui::money(d.tax()) << endl;
    out << "  Чистый доход:            " << ui::money(d.netProfit()) << endl;
    out << "  К выплате после налога:  " << ui::money(d.netAmount()) << endl;
    out << "  Доходность после налога: " << ui::percent(d.effectiveYield()) << " годовых" << endl;
}

// ===========================================================
//   ФАЙЛ
// ===========================================================

void FinancialInstrument::write(ostream& out) const {
    out << ownerLogin << endl << title << endl << principal << endl << annualRate << endl
        << termMonths << endl << taxProfile.getName() << endl << taxProfile.getRate() << endl
        << taxProfile.getDeduction() << endl;
}

void FinancialInstrument::read(istream& in) {
    ownerLogin = readText(in);
    string text = readText(in);
    principal = readDouble(in);
    annualRate = readDouble(in);
    termMonths = readInt(in);
    string taxName = readText(in);
    double taxRate = readDouble(in);
    double taxDeduction = readDouble(in);
    if (!in) return;
    try {
        setTitle(text);
        setPrincipal(principal);
        setRate(annualRate);
        setTermMonths(termMonths);
        taxProfile = TaxProfile(taxName, taxRate, taxDeduction);
    } catch (const ValidationException&) {
        in.setstate(ios::failbit);         // неверные значения в файле – запись повреждена
    }
}

} // namespace finance
