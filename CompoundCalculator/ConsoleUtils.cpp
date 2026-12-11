// windows.h подключается ПЕРВЫМ, до заголовков с «using namespace std»:
// иначе в C++17 тип byte из windows.h конфликтует с std::byte (ошибка C2872 в Visual Studio)
#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include "ConsoleUtils.h"

#include <cctype>
#include <clocale>
#include <cstdio>
#include <cstdlib>



namespace finance {
namespace ui {

void setupConsole() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    // только кодировка символов: LC_ALL сменил бы и десятичный разделитель на запятую,
    // и тогда stod("2.35") и чтение цен из файла работали бы неверно
    setlocale(LC_CTYPE, "ru_RU.UTF-8");
}

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void waitEnter() {
    cout << endl << "Нажмите Enter для продолжения...";
    readLine();
}

void printHeader() {
    clearScreen();
    cout << "     КАЛЬКУЛЯТОР СЛОЖНЫХ ПРОЦЕНТОВ С УЧЁТОМ НАЛОГОВ  |  БГУИР  |  577901" << endl;
    cout << endl;
}

// ===========================================================
//   ЧТЕНИЕ СТРОКИ
// ===========================================================

#ifdef _WIN32
// В консоли Windows кириллица через cin в UTF-8 читается неверно,
// поэтому строку читаем функцией ReadConsoleW (UTF-16) и переводим в UTF-8.
// Если ввод перенаправлен из файла – возвращаем false и читаем обычным getline.
static bool readConsoleLine(string& line) {
    HANDLE handle = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    if (handle == INVALID_HANDLE_VALUE || !GetConsoleMode(handle, &mode)) return false;

    wstring wide;
    wchar_t buffer[256];
    DWORD count = 0;
    while (true) {
        if (!ReadConsoleW(handle, buffer, 256, &count, nullptr) || count == 0) break;
        wide.append(buffer, count);
        if (wide.back() == L'\n') break;
    }
    while (!wide.empty() && (wide.back() == L'\n' || wide.back() == L'\r')) wide.pop_back();

    int size = WideCharToMultiByte(CP_UTF8, 0, wide.data(), (int)wide.size(), nullptr, 0, nullptr, nullptr);
    line.assign(size, '\0');
    if (size > 0)
        WideCharToMultiByte(CP_UTF8, 0, wide.data(), (int)wide.size(), &line[0], size, nullptr, nullptr);
    return true;
}
#endif

string readLine() {
    string line;
#ifdef _WIN32
    if (readConsoleLine(line)) return line;
#endif
    if (!getline(cin, line)) {
        // ввод закончился (Ctrl+Z / конец файла) – корректно завершаем программу
        cout << endl << "Ввод завершён." << endl;
        exit(0);
    }
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return line;
}

static string trim(const string& text) {
    size_t begin = text.find_first_not_of(" \t");
    if (begin == string::npos) return "";
    size_t end = text.find_last_not_of(" \t");
    return text.substr(begin, end - begin + 1);
}

// ===========================================================
//   ВВОД ЧИСЕЛ И СТРОК С ПРОВЕРКОЙ
// ===========================================================

int inputInt(const string& prompt) {
    while (true) {
        cout << prompt;
        string text = trim(readLine());
        try {
            size_t pos = 0;
            int value = stoi(text, &pos);
            if (pos == text.size()) return value;
        } catch (const exception&) {
            // stoi выбрасывает invalid_argument / out_of_range – просто повторяем ввод
        }
        cout << "Ошибка! Введите целое число." << endl;
    }
}

int inputInt(const string& prompt, int minValue, int maxValue) {
    while (true) {
        int value = inputInt(prompt);
        if (value >= minValue && value <= maxValue) return value;
        cout << "Ошибка! Введите число от " << minValue << " до " << maxValue << "." << endl;
    }
}

double inputDouble(const string& prompt, double minValue) {
    while (true) {
        cout << prompt;
        string text = trim(readLine());
        for (char& c : text)
            if (c == ',') c = '.';      // разрешаем десятичную запятую
        try {
            size_t pos = 0;
            double value = stod(text, &pos);
            if (pos == text.size() && value >= minValue) return value;
        } catch (const exception&) {
        }
        cout << "Ошибка! Введите число не меньше " << minValue << "." << endl;
    }
}

double inputDouble(const string& prompt, double minValue, double maxValue) {
    while (true) {
        double value = inputDouble(prompt, minValue);
        if (value <= maxValue) return value;
        cout << "Ошибка! Введите число от " << minValue << " до " << maxValue << "." << endl;
    }
}

string inputString(const string& prompt) {
    while (true) {
        cout << prompt;
        string value = trim(readLine());
        if (!value.empty()) return value;
        cout << "Ошибка! Поле не может быть пустым." << endl;
    }
}

string inputOptional(const string& prompt) {
    cout << prompt;
    return trim(readLine());
}

bool inputYesNo(const string& prompt) {
    while (true) {
        string answer = toLower(inputString(prompt + " (д/н): "));
        if (answer == "д" || answer == "да" || answer == "y") return true;
        if (answer == "н" || answer == "нет" || answer == "n") return false;
        cout << "Ошибка! Введите «д» или «н»." << endl;
    }
}

// ===========================================================
//   РАБОТА С ТЕКСТОМ (UTF-8)
// ===========================================================

size_t textLength(const string& text) {
    size_t count = 0;
    for (unsigned char c : text)
        if ((c & 0xC0) != 0x80) count++;     // считаем только первые байты символов
    return count;
}

string toLower(const string& text) {
    string result;
    for (size_t i = 0; i < text.size(); i++) {
        unsigned char c = text[i];
        if (c < 0x80) {
            result += (char)tolower(c);
        } else if (i + 1 < text.size() && c == 0xD0) {
            unsigned char next = text[i + 1];
            if (next >= 0x90 && next <= 0x9F) {          // А–П -> а–п
                result += (char)0xD0; result += (char)(next + 0x20);
            } else if (next >= 0xA0 && next <= 0xAF) {   // Р–Я -> р–я
                result += (char)0xD1; result += (char)(next - 0x20);
            } else if (next == 0x81) {                   // Ё -> ё
                result += (char)0xD1; result += (char)0x91;
            } else {
                result += (char)c; result += (char)next;
            }
            i++;
        } else {
            result += (char)c;
        }
    }
    return result;
}

bool contains(const string& text, const string& part) {
    return toLower(text).find(toLower(part)) != string::npos;
}

// Сумма с разделением тысяч пробелом: 1234567.8 -> "1 234 567.80"
string money(double value) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%.2f", value < 0 ? -value : value);
    string digits(buf);
    size_t point = digits.find('.');
    string result = digits.substr(point);
    int counter = 0;
    for (size_t i = point; i > 0; i--) {
        if (counter == 3) { result.insert(result.begin(), ' '); counter = 0; }
        result.insert(result.begin(), digits[i - 1]);
        counter++;
    }
    if (value < -0.004) result = "-" + result;
    return result;
}

string percent(double value) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%.2f %%", value);
    return string(buf);
}

void cell(const string& text, size_t width) {
    cout << text;
    for (size_t i = textLength(text); i < width; i++) cout << " ";
}

} // namespace ui
} // namespace finance
