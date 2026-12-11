#include "PasswordHasher.h"

#include <cstdio>
#include <random>

namespace finance {

// Хеш-функция FNV-1a (64 бита): каждый байт смешивается с текущим значением
unsigned long long PasswordHasher::fnv1a(const string& data) {
    unsigned long long hashValue = 14695981039346656037ULL;   // начальное значение (offset basis)
    for (unsigned char c : data) {
        hashValue ^= c;
        hashValue *= 1099511628211ULL;                         // простое число FNV
    }
    return hashValue;
}

string PasswordHasher::generateSalt(int length) {
    static const char alphabet[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    random_device device;
    mt19937 generator(device());
    uniform_int_distribution<int> pick(0, (int)sizeof(alphabet) - 2);
    string salt;
    for (int i = 0; i < length; i++) salt += alphabet[pick(generator)];
    return salt;
}

// Пароль склеивается с солью и хешируется ROUNDS раз –
// по хешу нельзя восстановить пароль, а перебор становится медленным
string PasswordHasher::hash(const string& password, const string& salt) {
    unsigned long long value = fnv1a(salt + password);
    char buf[17];
    for (int i = 0; i < ROUNDS; i++) {
        snprintf(buf, sizeof(buf), "%016llx", value);
        value = fnv1a(salt + buf + password);
    }
    snprintf(buf, sizeof(buf), "%016llx", value);
    return string(buf);
}

bool PasswordHasher::verify(const string& password, const string& salt, const string& expectedHash) {
    return hash(password, salt) == expectedHash;
}

} // namespace finance
