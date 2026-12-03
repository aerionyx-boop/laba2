#include "HashTables.hpp"
#include <string_view>
#include <iostream>
#include <string>

using namespace std;

bool isNumber(const string& s) {
    if (s.empty()) return false;
    for (char c : s) if (c < '0' || c > '9') return false;
    return true;
}

uint64_t fold(const string& key, string* expression) {
    uint64_t sum = 0;
    const bool digits = isNumber(key);
    for (size_t i = 0; i < key.size(); i += 3) {
        const auto part = string_view(key).substr(i, 3);
        uint64_t value = 0;
        for (unsigned char byte : part)
            value = digits ? value * 10 + (byte - '0') : value * 256 + byte;
        sum += value;
        if (expression) {
            if (i != 0) *expression += '+';
            if (digits) expression->append(part);
            else *expression += to_string(value);
        }
    }
    return sum;
}

uint64_t foldHash(const string& key) {
    return fold(key, nullptr);
}

int main(int argc, char** argv) {
    ProbingHashTable table(Probing::doubleHash, 8, foldHash);
    auto show = [&](const string& key) {
        string expression;
        const auto hash = fold(key, &expression);
        table.insert(key, to_string(hash));
        cout << expression << " = " << hash << '\n';
        if (argc == 1) {
            cout << "Начальный индекс: " << table.index(key)
                 << ", ячейка после пробирования: " << table.find(key).index << '\n';
        }
    };
    if (argc > 1) {
        for (int i = 1; i < argc; ++i) show(argv[i]);
    } else {
        cout << "Введите ключи через пробел (Ctrl+D — конец ввода): " << endl;
        string key;
        while (cin >> key) show(key);
        cout << "\nТаблица с двойным хешированием и свёрткой:\n";
        table.print(cout);
    }
}
