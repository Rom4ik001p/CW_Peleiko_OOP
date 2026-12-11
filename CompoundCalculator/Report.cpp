#include "Report.h"

#include <ctime>
#include <fstream>
#include <map>

#include "CalculatorSystem.h"
#include "ConsoleUtils.h"
#include "Exceptions.h"

namespace finance {

int Report::createdCount = 0;

static string nowText(const char* format) {
    time_t now = time(nullptr);
    tm local = *localtime(&now);
    char buf[32];
    strftime(buf, sizeof(buf), format, &local);
    return string(buf);
}

Report::Report(const string& title, const string& author, bool withSchedule)
    : title(title), author(author), withSchedule(withSchedule) {}

void Report::writeSchedule(ostream& out, const FinancialInstrument& deposit) const {
    out << "  График по годам:" << endl;
    out << "    Месяц   Внесено           Сумма на счёте    Проценты          Налог" << endl;
    for (const ScheduleRow& row : deposit.schedule(12)) {
        out << "    ";
        string cells[] = { to_string(row.month), ui::money(row.invested), ui::money(row.balance),
                           ui::money(row.interest), ui::money(row.tax) };
        size_t widths[] = { 8, 18, 18, 18, 0 };
        for (int i = 0; i < 5; i++) {
            out << cells[i];
            for (size_t k = ui::textLength(cells[i]); k < widths[i]; k++) out << ' ';
        }
        out << endl;
    }
}

ostream& operator<<(ostream& out, const Report& report) {
    CalculatorSystem& system = CalculatorSystem::getInstance();
    out << "==============================================================================" << endl;
    out << "  " << report.title << endl;
    out << "  Сформирован: " << nowText("%d.%m.%Y %H:%M") << ", пользователь: " << report.author << endl;
    out << "==============================================================================" << endl;

    // группировка по владельцам: std::map хранит ключи отсортированными
    map<string, vector<shared_ptr<FinancialInstrument>>> byOwner;
    for (const shared_ptr<FinancialInstrument>& d : report.items) byOwner[d->getOwnerLogin()].push_back(d);

    for (const auto& group : byOwner) {
        out << endl << "Клиент: " << system.getFullName(group.first) << " (" << group.first << ")" << endl;
        out << "------------------------------------------------------------------------------" << endl;
        for (const shared_ptr<FinancialInstrument>& d : group.second) {
            printDetailedAnalysis(out, *d);                 // дружественная функция
            if (report.withSchedule) report.writeSchedule(out, *d);
            out << endl;
        }
        double invested, interest, tax, net;
        CalculatorSystem::computeSummary(group.second, invested, interest, tax, net);
        out << "Итого по клиенту: внесено " << ui::money(invested) << ", проценты " << ui::money(interest)
            << ", налог " << ui::money(tax) << ", к выплате " << ui::money(net) << endl;
    }

    double invested, interest, tax, net;
    CalculatorSystem::computeSummary(report.items, invested, interest, tax, net);
    out << endl << "==============================================================================" << endl;
    out << "ИТОГО ПО ОТЧЁТУ (вкладов: " << report.items.size() << ")" << endl;
    out << "  Внесено собственных средств: " << ui::money(invested) << endl;
    out << "  Начислено процентов:         " << ui::money(interest) << endl;
    out << "  Удержано налогов:            " << ui::money(tax) << endl;
    out << "  К выплате после налога:      " << ui::money(net) << endl;
    out << "==============================================================================" << endl;
    return out;
}

string Report::saveToFile() const {
    if (items.empty()) throw ValidationException("Нет вкладов для отчёта");
    string fileName = "report_" + author + "_" + nowText("%Y%m%d_%H%M%S") + ".txt";
    ofstream file(fileName);
    if (!file.is_open()) throw FileException(fileName, "не удалось создать файл отчёта");
    file << *this;
    if (file.fail()) throw FileException(fileName, "ошибка записи");
    createdCount++;
    return fileName;
}

} // namespace finance
