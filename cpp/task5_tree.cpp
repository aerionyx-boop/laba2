#include "LevelSearchTree.hpp"
#include <charconv>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace std;

int64_t parseKey(const string& token) {
    int64_t key;
    const auto end = token.data() + token.size();
    const bool plus = !token.empty() && token.front() == '+';
    const auto start = token.data() + plus;
    const auto result = from_chars(start, end, key);
    if (result.ec != errc{} || result.ptr != end || (plus && *start == '-'))
        throw runtime_error("ожидалось целое число: " + token);
    return key;
}

int main(int argc, char** argv) {
    LevelSearchTree tree;
    try {
        if (argc == 1) {
            cout << "Введите числа (0 — конец ввода): ";
            string token;
            while (cin >> token) {
                const auto key = parseKey(token);
                if (key == 0) break;
                tree.insert(key);
            }
            if (cin.bad()) throw runtime_error("не удалось прочитать ключи дерева");
        } else {
            for (int i = 1; i < argc; ++i) {
                tree.insert(parseKey(argv[i]));
            }
        }
        bool first = true;
        for (const auto key : tree.rightView()) {
            cout << (first ? "" : ", ") << key;
            first = false;
        }
        cout << '\n';
    } catch (const exception& error) {
        cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
