#include "User.h"

#include <cctype>

#include "Exceptions.h"
#include "PasswordHasher.h"

namespace finance {

User::User() : role(ROLE_CLIENT), blocked(false) {}

User::User(const string& login, const string& password, const string& fullName, Role role)
    : login(login), fullName(fullName), role(role), blocked(false) {
    validateLogin(login);
    setPassword(password);
}

string User::getRoleName() const {
    return role == ROLE_ADMIN ? "Администратор" : "Клиент";
}

void User::setFullName(const string& name) {
    if (name.empty()) throw ValidationException("ФИО не может быть пустым");
    fullName = name;
}

void User::setPassword(const string& password) {
    validatePassword(password);
    salt = PasswordHasher::generateSalt();
    passwordHash = PasswordHasher::hash(password, salt);
}

bool User::checkPassword(const string& password) const {
    return PasswordHasher::verify(password, salt, passwordHash);
}

void User::validateLogin(const string& login) {
    if (login.size() < 3 || login.size() > 20)
        throw ValidationException("Логин должен содержать от 3 до 20 символов");
    for (unsigned char c : login)
        if (!isalnum(c) && c != '_')
            throw ValidationException("Логин может содержать только латинские буквы, цифры и «_»");
}

void User::validatePassword(const string& password) {
    if (password.size() < 6) throw ValidationException("Пароль должен содержать не менее 6 символов");
    if (password.find(' ') != string::npos) throw ValidationException("Пароль не должен содержать пробелов");
}

void User::write(ostream& out) const {
    out << login << endl << salt << endl << passwordHash << endl
        << fullName << endl << (int)role << endl << (blocked ? 1 : 0) << endl;
}

void User::read(istream& in) {
    login = readText(in);
    salt = readText(in);
    passwordHash = readText(in);
    fullName = readText(in);
    int roleCode = readInt(in);
    blocked = readInt(in) == 1;
    if (roleCode != ROLE_ADMIN && roleCode != ROLE_CLIENT) in.setstate(ios::failbit);
    role = (Role)roleCode;
}

} // namespace finance
