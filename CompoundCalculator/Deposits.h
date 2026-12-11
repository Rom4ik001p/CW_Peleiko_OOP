// ===========================================================
//   ВИДЫ ВКЛАДОВ (иерархия наследования)
//
//   Entity  ->  FinancialInstrument  ->  SimpleDeposit
//                                          -> CompoundDeposit
//                                               -> ReplenishableDeposit
// ===========================================================
#pragma once
#include <memory>
#include <string>
#include <vector>

#include "FinancialInstrument.h"

using namespace std;

namespace finance {

// Простой процент: проценты начисляются только на первоначальную сумму
class SimpleDeposit : public FinancialInstrument {
public:
    SimpleDeposit() = default;
    SimpleDeposit(const string& owner, const string& title, double principal, double rate,
                  int months, const TaxProfile& tax);

    using FinancialInstrument::grossAmount;              // не скрывать перегрузку без параметров
    int getTypeCode() const override { return 1; }
    string getTypeName() const override { return "Простой процент"; }
    double grossAmount(int months) const override;
};

// Сложный процент: проценты периодически капитализируются (прибавляются к сумме)
class CompoundDeposit : public SimpleDeposit {
protected:
    int capitalizationsPerYear;         // 1, 2, 4 или 12

public:
    CompoundDeposit();
    CompoundDeposit(const string& owner, const string& title, double principal, double rate,
                    int months, const TaxProfile& tax, int capitalizationsPerYear);

    int getCapitalizations() const { return capitalizationsPerYear; }
    void setCapitalizations(int perYear);
    static bool isValidCapitalization(int perYear);
    static string capitalizationName(int perYear);      // «ежемесячно» …

    using FinancialInstrument::grossAmount;
    int getTypeCode() const override { return 2; }
    string getTypeName() const override { return "Сложный процент"; }
    double grossAmount(int months) const override;
    string describeConditions() const override;

    void write(ostream& out) const override;
    void read(istream& in) override;
};

// Сложный процент с ежемесячным пополнением
class ReplenishableDeposit : public CompoundDeposit {
private:
    double monthlyAddition;             // пополнение в конце каждого месяца, кроме последнего

public:
    ReplenishableDeposit();
    ReplenishableDeposit(const string& owner, const string& title, double principal, double rate,
                         int months, const TaxProfile& tax, int capitalizationsPerYear, double monthlyAddition);

    double getMonthlyAddition() const { return monthlyAddition; }
    void setMonthlyAddition(double value);

    using FinancialInstrument::grossAmount;
    using FinancialInstrument::investedAmount;
    int getTypeCode() const override { return 3; }
    string getTypeName() const override { return "С пополнением"; }
    double grossAmount(int months) const override;
    double investedAmount(int months) const override;
    string describeConditions() const override;

    void write(ostream& out) const override;
    void read(istream& in) override;
};

// ===========================================================
//   ФАБРИКА: создаёт вклад нужного вида по коду (паттерн «Фабричный метод»)
// ===========================================================
class DepositFactory {
public:
    DepositFactory() = delete;
    static shared_ptr<FinancialInstrument> create(int typeCode);
    static vector<string> typeNames();
};

} // namespace finance
