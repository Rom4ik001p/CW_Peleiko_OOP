#include "TaxProfile.h"

#include "Exceptions.h"

namespace finance {

TaxProfile::TaxProfile() : rate(0), deduction(0) {}

TaxProfile::TaxProfile(const string& name, double rate, double deduction) : rate(0), deduction(0) {
    setName(name);
    setRate(rate);
    setDeduction(deduction);
}

void TaxProfile::setName(const string& newName) {
    if (newName.empty()) throw ValidationException("Название налогового режима не может быть пустым");
    name = newName;
}

void TaxProfile::setRate(double newRate) {
    if (newRate < 0 || newRate >= 100) throw ValidationException("Ставка налога должна быть от 0 до 100 %");
    rate = newRate;
}

void TaxProfile::setDeduction(double newDeduction) {
    if (newDeduction < 0) throw ValidationException("Необлагаемая сумма не может быть отрицательной");
    deduction = newDeduction;
}

double TaxProfile::taxFor(double income) const {
    double taxable = income - deduction;
    return taxable > 0 ? taxable * rate / 100.0 : 0.0;
}

void TaxProfile::write(ostream& out) const {
    out << name << endl << rate << endl << deduction << endl;
}

void TaxProfile::read(istream& in) {
    name = readText(in);
    rate = readDouble(in);
    deduction = readDouble(in);
    if (name.empty() || rate < 0 || rate >= 100 || deduction < 0) in.setstate(ios::failbit);
}

} // namespace finance
