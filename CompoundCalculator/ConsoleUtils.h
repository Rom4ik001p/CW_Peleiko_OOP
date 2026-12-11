// ===========================================================
//   ВВОД С КЛАВИАТУРЫ И ОФОРМЛЕНИЕ КОНСОЛИ
// ===========================================================
#pragma once
#include <iostream>
#include <sstream>
#include <string>

using namespace std;

namespace finance {
namespace ui {

void setupConsole();
void clearScreen();
void waitEnter();
void printHeader();

// встроенная (inline) функция – короткая и вызывается очень часто
inline void printLine(int width = 90) {
    cout << string(width, '-') << endl;
}

string readLine();                                       // строка с клавиатуры (кириллица в Windows)
int    inputInt(const string& prompt);                   // любое целое
int    inputInt(const string& prompt, int minValue, int maxValue);   // перегрузка: целое в диапазоне
double inputDouble(const string& prompt, double minValue = 0);
double inputDouble(const string& prompt, double minValue, double maxValue);  // перегрузка: число в диапазоне
string inputString(const string& prompt);                // непустая строка
string inputOptional(const string& prompt);              // пустая строка = «не изменять»
bool   inputYesNo(const string& prompt);

size_t textLength(const string& text);                   // длина в символах (UTF-8)
string toLower(const string& text);                      // нижний регистр, в т.ч. кириллица
bool   contains(const string& text, const string& part); // поиск без учёта регистра
string money(double value);                              // 1234.5 -> "1 234.50"
string percent(double value);                            // 13 -> "13.00 %"

// Вывод значения в колонку заданной ширины
void cell(const string& text, size_t width);

// Шаблонная функция для чисел и других типов, у которых есть operator<<
template <typename T>
void cell(const T& value, size_t width) {
    ostringstream out;
    out << value;
    cell(out.str(), width);
}

} // namespace ui
} // namespace finance
