// ===========================================================
//   ХЕШИРОВАНИЕ ПАРОЛЕЙ (соль + многократный хеш)
// ===========================================================
#pragma once
#include <string>

using namespace std;

namespace finance {

class PasswordHasher {
private:
    static const int ROUNDS = 1000;                 // статическая константа – число раундов
    static unsigned long long fnv1a(const string& data);

public:
    PasswordHasher() = delete;                      // класс только со статическими методами

    static string generateSalt(int length = 16);
    static string hash(const string& password, const string& salt);
    static bool verify(const string& password, const string& salt, const string& expectedHash);
};

} // namespace finance
