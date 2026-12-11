// ===========================================================
//   АБСТРАКТНЫЙ ФИНАНСОВЫЙ ИНСТРУМЕНТ (вклад)
//   Общие поля всех вкладов и расчёт налога и чистого дохода.
//   Как именно растёт сумма, решают наследники (grossAmount).
// ===========================================================
#pragma once
#include <string>
#include <vector>

#include "Entity.h"
#include "TaxProfile.h"

using namespace std;

namespace finance {

// Строка графика начислений
struct ScheduleRow {
    int    month;        // номер месяца от открытия вклада
    double invested;     // внесено собственных средств на эту дату
    double balance;      // сумма на счёте
    double interest;     // начислено процентов всего
    double tax;          // налог, если закрыть вклад в этот момент
};

class FinancialInstrument : public Entity {
protected:
    string     ownerLogin;      // клиент, которому принадлежит расчёт
    char*      title;           // название вклада – динамическая память
    double     principal;       // первоначальная сумма
    double     annualRate;      // годовая ставка, %
    int        termMonths;      // срок, месяцев
    TaxProfile taxProfile;      // налоговый режим (композиция)

    static const int MAX_TERM = 600;          // 50 лет

    void copyTitle(const char* text);         // выделяет память и копирует строку

public:
    FinancialInstrument();
    FinancialInstrument(const string& owner, const string& title,
                        double principal, double rate, int months, const TaxProfile& tax);
    FinancialInstrument(const FinancialInstrument& other);              // глубокое копирование
    FinancialInstrument& operator=(const FinancialInstrument& other);
    ~FinancialInstrument() override;

    // --- доступ к полям ---
    const string& getOwnerLogin() const { return ownerLogin; }
    string getTitle() const { return title; }
    double getPrincipal() const { return principal; }
    double getRate() const { return annualRate; }
    int getTermMonths() const { return termMonths; }
    const TaxProfile& getTaxProfile() const { return taxProfile; }

    void setOwnerLogin(const string& login) { ownerLogin = login; }
    void setTitle(const string& text);
    void setPrincipal(double value);
    void setRate(double value);
    void setTermMonths(int months);
    void setTaxProfile(const TaxProfile& profile) { taxProfile = profile; }

    // --- чисто виртуальные функции: класс абстрактный ---
    virtual int getTypeCode() const = 0;                  // код вида вклада в файле
    virtual string getTypeName() const = 0;               // «Простой процент» …
    virtual double grossAmount(int months) const = 0;     // сумма на счёте через months месяцев

    // --- виртуальные функции с реализацией по умолчанию ---
    virtual double investedAmount(int months) const;      // внесено собственных средств
    virtual string describeConditions() const;            // условия вклада одной строкой

    // --- общие расчёты (перегрузка: без параметра – на весь срок) ---
    double grossAmount() const { return grossAmount(termMonths); }
    double investedAmount() const { return investedAmount(termMonths); }
    double interest() const;                  // начисленные проценты за весь срок
    double tax() const;                       // налог с процентного дохода
    double netAmount() const;                 // к выплате после налога
    double netProfit() const;                 // чистый доход
    double effectiveYield() const;            // доходность после налога, % годовых
    vector<ScheduleRow> schedule(int stepMonths) const;   // график начислений

    // --- перегруженные операторы ---
    bool operator<(const FinancialInstrument& other) const;   // сравнение по сумме к выплате
    bool operator==(const FinancialInstrument& other) const;  // одинаковые условия вклада
    FinancialInstrument& operator+=(double amount);           // пополнение первоначальной суммы
    friend double operator+(const FinancialInstrument& a, const FinancialInstrument& b);

    // дружественная функция – подробный расчёт с доступом к закрытым полям
    friend void printDetailedAnalysis(ostream& out, const FinancialInstrument& deposit);

    void write(ostream& out) const override;
    void read(istream& in) override;
};

double operator+(const FinancialInstrument& a, const FinancialInstrument& b);
void printDetailedAnalysis(ostream& out, const FinancialInstrument& deposit);

} // namespace finance
