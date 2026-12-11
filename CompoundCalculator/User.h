// ===========================================================
//   ПОЛЬЗОВАТЕЛЬ СИСТЕМЫ (администратор или клиент)
// ===========================================================
#pragma once
#include <string>

#include "Entity.h"

using namespace std;

namespace finance {

enum Role { ROLE_ADMIN = 1, ROLE_CLIENT = 2 };

class User : public Entity {
private:
    string login;
    string salt;                // случайная соль, своя у каждого пользователя
    string passwordHash;        // пароль хранится только в виде хеша
    string fullName;
    Role   role;
    bool   blocked;

public:
    User();
    User(const string& login, const string& password, const string& fullName, Role role);

    const string& getLogin() const { return login; }
    const string& getFullName() const { return fullName; }
    Role getRole() const { return role; }
    string getRoleName() const;
    bool isAdmin() const { return role == ROLE_ADMIN; }
    bool isBlocked() const { return blocked; }

    void setFullName(const string& name);
    void setRole(Role newRole) { role = newRole; }
    void setBlocked(bool value) { blocked = value; }
    void setPassword(const string& password);         // новая соль + новый хеш
    bool checkPassword(const string& password) const;

    static void validateLogin(const string& login);    // статические проверки
    static void validatePassword(const string& password);

    void write(ostream& out) const override;
    void read(istream& in) override;
};

} // namespace finance
