#include "Deposits.h"

#include <cmath>

#include "ConsoleUtils.h"
#include "Exceptions.h"

namespace finance {

// ===========================================================
//   ПРОСТОЙ ПРОЦЕНТ:  S = P * (1 + r * m / 12)
// ===========================================================

SimpleDeposit::SimpleDeposit(const string& owner, const string& title, double principal, double rate,
                             int months, const TaxProfile& tax)
    : FinancialInstrument(owner, title, principal, rate, months, tax) {}

double SimpleDeposit::grossAmount(int months) const {
    return principal * (1.0 + annualRate / 100.0 * months / 12.0);
}

// ===========================================================
//   СЛОЖНЫЙ ПРОЦЕНТ:  S = P * (1 + r / n) ^ k,
//   k – число полных периодов капитализации; за неполный период
//   проценты начисляются без капитализации
// ===========================================================

CompoundDeposit::CompoundDeposit() : capitalizationsPerYear(12) {}

CompoundDeposit::CompoundDeposit(const string& owner, const string& title, double principal, double rate,
                                 int months, const TaxProfile& tax, int perYear)
    : SimpleDeposit(owner, title, principal, rate, months, tax), capitalizationsPerYear(12) {
    setCapitalizations(perYear);
}

bool CompoundDeposit::isValidCapitalization(int perYear) {
    return perYear == 1 || perYear == 2 || perYear == 4 || perYear == 12;
}

void CompoundDeposit::setCapitalizations(int perYear) {
    if (!isValidCapitalization(perYear))
        throw ValidationException("Капитализация возможна 1, 2, 4 или 12 раз в год");
    capitalizationsPerYear = perYear;
}

string CompoundDeposit::capitalizationName(int perYear) {
    switch (perYear) {
    case 1:  return "ежегодно";
    case 2:  return "раз в полгода";
    case 4:  return "ежеквартально";
    case 12: return "ежемесячно";
    default: return "?";
    }
}

double CompoundDeposit::grossAmount(int months) const {
    int periodLength = 12 / capitalizationsPerYear;         // длина периода в месяцах
    int periods = months / periodLength;
    int restMonths = months % periodLength;
    double periodRate = annualRate / 100.0 / capitalizationsPerYear;
    double amount = principal * pow(1.0 + periodRate, periods);
    return amount * (1.0 + annualRate / 100.0 * restMonths / 12.0);
}

string CompoundDeposit::describeConditions() const {
    return FinancialInstrument::describeConditions() + ", капитализация " + capitalizationName(capitalizationsPerYear);
}

void CompoundDeposit::write(ostream& out) const {
    FinancialInstrument::write(out);
    out << capitalizationsPerYear << endl;
}

void CompoundDeposit::read(istream& in) {
    FinancialInstrument::read(in);
    int perYear = readInt(in);
    if (in && isValidCapitalization(perYear)) capitalizationsPerYear = perYear;
    else in.setstate(ios::failbit);
}

// ===========================================================
//   СЛОЖНЫЙ ПРОЦЕНТ С ПОПОЛНЕНИЕМ – помесячное моделирование:
//   каждый месяц начисляются проценты на текущий остаток, в конце
//   периода капитализации они прибавляются к остатку, затем вносится пополнение
// ===========================================================

ReplenishableDeposit::ReplenishableDeposit() : monthlyAddition(0) {}

ReplenishableDeposit::ReplenishableDeposit(const string& owner, const string& title, double principal,
                                           double rate, int months, const TaxProfile& tax,
                                           int perYear, double addition)
    : CompoundDeposit(owner, title, principal, rate, months, tax, perYear), monthlyAddition(0) {
    setMonthlyAddition(addition);
}

void ReplenishableDeposit::setMonthlyAddition(double value) {
    if (value < 0 || value > 1e10) throw ValidationException("Пополнение не может быть отрицательным");
    monthlyAddition = value;
}

double ReplenishableDeposit::grossAmount(int months) const {
    int periodLength = 12 / capitalizationsPerYear;
    double balance = principal;
    double accrued = 0;                                     // начислено, но ещё не капитализировано
    for (int month = 1; month <= months; month++) {
        accrued += balance * annualRate / 100.0 / 12.0;
        if (month % periodLength == 0 || month == months) {
            balance += accrued;
            accrued = 0;
        }
        if (month < months) balance += monthlyAddition;
    }
    return balance;
}

double ReplenishableDeposit::investedAmount(int months) const {
    return months > 0 ? principal + monthlyAddition * (months - 1) : principal;
}

string ReplenishableDeposit::describeConditions() const {
    return CompoundDeposit::describeConditions() + ", пополнение " + ui::money(monthlyAddition) + " в мес.";
}

void ReplenishableDeposit::write(ostream& out) const {
    CompoundDeposit::write(out);
    out << monthlyAddition << endl;
}

void ReplenishableDeposit::read(istream& in) {
    CompoundDeposit::read(in);
    double value = readDouble(in);
    if (in && value >= 0) monthlyAddition = value;
    else in.setstate(ios::failbit);
}

// ===========================================================
//   ФАБРИКА
// ===========================================================

shared_ptr<FinancialInstrument> DepositFactory::create(int typeCode) {
    switch (typeCode) {
    case 1: return make_shared<SimpleDeposit>();
    case 2: return make_shared<CompoundDeposit>();
    case 3: return make_shared<ReplenishableDeposit>();
    default: throw ValidationException("Неизвестный вид вклада: " + to_string(typeCode));
    }
}

vector<string> DepositFactory::typeNames() {
    return { "Простой процент", "Сложный процент", "С пополнением" };
}

} // namespace finance
