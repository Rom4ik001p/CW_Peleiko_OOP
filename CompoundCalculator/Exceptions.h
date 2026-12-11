// ===========================================================
//   СОБСТВЕННЫЕ КЛАССЫ ИСКЛЮЧЕНИЙ
// ===========================================================
#pragma once
#include <exception>
#include <string>

using namespace std;

namespace finance {

// Базовый класс всех исключений программы
class FinanceException : public exception {
protected:
    string message;
public:
    explicit FinanceException(const string& message) : message(message) {}
    const char* what() const noexcept override { return message.c_str(); }
};

// Неверные данные: отрицательная сумма, ставка вне диапазона, пустое поле и т.п.
class ValidationException : public FinanceException {
public:
    explicit ValidationException(const string& message) : FinanceException(message) {}
};

// Неверный логин или пароль, заблокированная учётная запись, нет прав
class AuthException : public FinanceException {
public:
    explicit AuthException(const string& message) : FinanceException(message) {}
};

// Запись с указанным кодом не найдена
class NotFoundException : public FinanceException {
public:
    NotFoundException(const string& what, int id)
        : FinanceException(what + " с ID = " + to_string(id) + " не найден(а)") {}
};

// Ошибка чтения или записи файла
class FileException : public FinanceException {
public:
    FileException(const string& fileName, const string& reason)
        : FinanceException("Файл " + fileName + ": " + reason) {}
};

} // namespace finance
