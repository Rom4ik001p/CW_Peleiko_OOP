// ===========================================================
//   АБСТРАКТНЫЙ БАЗОВЫЙ КЛАСС ВСЕХ ЗАПИСЕЙ
//   (пользователь, налоговый режим, вклад)
// ===========================================================
#pragma once
#include <iostream>
#include <string>

using namespace std;

namespace finance {

class Entity {
protected:
    int id;
    static int aliveCount;          // статическое поле: сколько объектов существует сейчас

    // Вспомогательные методы чтения полей из файла (одно поле – одна строка)
    static string readText(istream& in);
    static int readInt(istream& in);
    static double readDouble(istream& in);

public:
    Entity();
    explicit Entity(int id);
    Entity(const Entity& other);
    Entity& operator=(const Entity& other) = default;
    virtual ~Entity();              // виртуальный деструктор – удаление через указатель на базу

    int getId() const { return id; }
    void setId(int newId) { id = newId; }
    static int getAliveCount() { return aliveCount; }

    // Чисто виртуальные функции – класс абстрактный
    virtual void write(ostream& out) const = 0;        // запись полей в файл
    virtual void read(istream& in) = 0;                // чтение полей из файла

    // Дружественные операторы ввода/вывода вызывают виртуальные write/read
    friend ostream& operator<<(ostream& out, const Entity& entity);
    friend istream& operator>>(istream& in, Entity& entity);
};

} // namespace finance
