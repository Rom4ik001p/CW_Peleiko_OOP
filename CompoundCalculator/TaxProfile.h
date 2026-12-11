// ===========================================================
//   НАЛОГОВЫЙ РЕЖИМ: ставка налога на процентный доход
//   и необлагаемая сумма дохода (вычет). Значения задаёт администратор.
// ===========================================================
#pragma once
#include <string>

#include "Entity.h"

using namespace std;

namespace finance {

class TaxProfile : public Entity {
private:
    string name;
    double rate;           // ставка налога, %
    double deduction;      // необлагаемая часть процентного дохода, ден. ед.

public:
    TaxProfile();
    TaxProfile(const string& name, double rate, double deduction);

    const string& getName() const { return name; }
    double getRate() const { return rate; }
    double getDeduction() const { return deduction; }

    void setName(const string& newName);
    void setRate(double newRate);
    void setDeduction(double newDeduction);

    // Налог с процентного дохода income (передача по значению)
    double taxFor(double income) const;

    void write(ostream& out) const override;
    void read(istream& in) override;
};

} // namespace finance
