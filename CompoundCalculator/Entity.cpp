#include "Entity.h"

namespace finance {

int Entity::aliveCount = 0;

Entity::Entity() : id(0) { aliveCount++; }
Entity::Entity(int id) : id(id) { aliveCount++; }
Entity::Entity(const Entity& other) : id(other.id) { aliveCount++; }
Entity::~Entity() { aliveCount--; }

string Entity::readText(istream& in) {
    string line;
    getline(in, line);
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return line;
}

int Entity::readInt(istream& in) {
    string line = readText(in);
    try {
        size_t pos = 0;
        int value = stoi(line, &pos);
        if (pos == line.size()) return value;
    } catch (const exception&) {
    }
    in.setstate(ios::failbit);      // не число – помечаем поток как ошибочный
    return 0;
}

double Entity::readDouble(istream& in) {
    string line = readText(in);
    try {
        size_t pos = 0;
        double value = stod(line, &pos);
        if (pos == line.size()) return value;
    } catch (const exception&) {
    }
    in.setstate(ios::failbit);
    return 0;
}

ostream& operator<<(ostream& out, const Entity& entity) {
    out << entity.id << endl;
    entity.write(out);              // поля конкретного класса (полиморфный вызов)
    return out;
}

istream& operator>>(istream& in, Entity& entity) {
    entity.id = Entity::readInt(in);
    if (in) entity.read(in);
    return in;
}

} // namespace finance
