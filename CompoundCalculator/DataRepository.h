// ===========================================================
//   ШАБЛОН КЛАССА – ХРАНИЛИЩЕ ЗАПИСЕЙ ОДНОГО ВИДА
//   DataRepository<User>, DataRepository<TaxProfile>, DataRepository<FinancialInstrument>
// ===========================================================
#pragma once
#include <algorithm>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include "Exceptions.h"

using namespace std;

namespace finance {

template <class T>
class DataRepository {
private:
    vector<shared_ptr<T>> items;     // контейнер STL с умными указателями
    int    nextId;                   // код для следующей новой записи
    string fileName;
    string entityName;               // «Пользователь», «Вклад» – для сообщений об ошибках

public:
    DataRepository(const string& fileName, const string& entityName)
        : nextId(1), fileName(fileName), entityName(entityName) {}

    const string& getFileName() const { return fileName; }
    int size() const { return (int)items.size(); }
    bool isEmpty() const { return items.empty(); }
    const vector<shared_ptr<T>>& getAll() const { return items; }
    void clear() { items.clear(); nextId = 1; }

    // Добавление новой записи: присваивается следующий свободный код
    int add(shared_ptr<T> item) {
        item->setId(nextId++);
        items.push_back(item);
        return item->getId();
    }

    shared_ptr<T> findById(int id) const {
        for (const shared_ptr<T>& item : items)
            if (item->getId() == id) return item;
        return nullptr;
    }

    // Как findById, но при отсутствии записи выбрасывает исключение
    shared_ptr<T> getById(int id) const {
        shared_ptr<T> item = findById(id);
        if (!item) throw NotFoundException(entityName, id);
        return item;
    }

    bool remove(int id) {
        for (auto it = items.begin(); it != items.end(); ++it) {
            if ((*it)->getId() == id) {
                items.erase(it);
                return true;
            }
        }
        return false;
    }

    // Шаблонный метод: все записи, удовлетворяющие условию (лямбда или функтор)
    template <class Predicate>
    vector<shared_ptr<T>> findIf(Predicate condition) const {
        vector<shared_ptr<T>> result;
        for (const shared_ptr<T>& item : items)
            if (condition(*item)) result.push_back(item);
        return result;
    }

    template <class Predicate>
    int countIf(Predicate condition) const {
        return (int)count_if(items.begin(), items.end(),
                             [&](const shared_ptr<T>& item) { return condition(*item); });
    }

    // Шаблонный метод: отсортированная копия списка (сам список не меняется)
    template <class Compare>
    vector<shared_ptr<T>> sortedBy(Compare less) const {
        vector<shared_ptr<T>> result = items;
        sort(result.begin(), result.end(),
             [&](const shared_ptr<T>& a, const shared_ptr<T>& b) { return less(*a, *b); });
        return result;
    }

    // Запись в файл: количество, затем записи (prefix пишет строку перед записью,
    // например код вида вклада)
    template <class Prefix>
    void save(Prefix prefix) const {
        ofstream file(fileName);
        if (!file.is_open()) throw FileException(fileName, "не удалось открыть для записи");
        file << items.size() << endl;
        for (const shared_ptr<T>& item : items) {
            prefix(file, *item);
            file << *item;                       // перегруженный operator<< для Entity
        }
        if (file.fail()) throw FileException(fileName, "ошибка записи");
    }

    void save() const {
        save([](ostream&, const T&) {});
    }

    // Чтение из файла. maker(in) создаёт пустой объект нужного класса.
    // Возвращает false, если файла нет (первый запуск).
    template <class Maker>
    bool load(Maker maker) {
        items.clear();
        nextId = 1;
        ifstream file(fileName);
        if (!file.is_open()) return false;

        string line;
        if (!getline(file, line)) return true;   // пустой файл – пустой список
        int total = 0;
        try {
            total = stoi(line);
        } catch (const exception&) {
            throw FileException(fileName, "первая строка должна содержать количество записей");
        }
        for (int i = 1; i <= total; i++) {
            shared_ptr<T> item;
            try {
                item = maker(file);
            } catch (const FinanceException& e) {
                throw FileException(fileName, "запись " + to_string(i) + ": " + e.what());
            }
            if (!(file >> *item))                // перегруженный operator>> для Entity
                throw FileException(fileName, "запись " + to_string(i) + " повреждена");
            if (findById(item->getId()))
                throw FileException(fileName, "повторяется ID " + to_string(item->getId()));
            items.push_back(item);
            nextId = max(nextId, item->getId() + 1);
        }
        return true;
    }

    bool load() {
        return load([](istream&) { return make_shared<T>(); });
    }
};

} // namespace finance
