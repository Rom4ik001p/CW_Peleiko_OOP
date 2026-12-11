// ===========================================================
//   ОТЧЁТ ПО ВКЛАДАМ (реализация заказа) – вывод на экран и в файл
// ===========================================================
#pragma once
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "FinancialInstrument.h"

using namespace std;

namespace finance {

class Report {
private:
    string title;
    string author;                                      // кто сформировал отчёт
    vector<shared_ptr<FinancialInstrument>> items;
    bool withSchedule;                                  // добавлять ли годовой график по каждому вкладу
    static int createdCount;                            // сколько отчётов сформировано за сеанс

    void writeSchedule(ostream& out, const FinancialInstrument& deposit) const;

public:
    Report(const string& title, const string& author, bool withSchedule);

    void add(const shared_ptr<FinancialInstrument>& deposit) { items.push_back(deposit); }
    bool isEmpty() const { return items.empty(); }

    string saveToFile() const;                          // возвращает имя созданного файла
    static int getCreatedCount() { return createdCount; }

    friend ostream& operator<<(ostream& out, const Report& report);
};

ostream& operator<<(ostream& out, const Report& report);

} // namespace finance
