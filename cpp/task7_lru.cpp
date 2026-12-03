#include <charconv>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

using namespace std;

class LRUCache {
    struct Node {
        string key;
        Node* prev = nullptr;
        Node* next = nullptr;
    };

    struct AccessOrder {
        Node* head = nullptr;
        Node* tail = nullptr;

        void append(Node* node) {
            node->prev = tail;
            node->next = nullptr;
            if (tail) tail->next = node;
            else head = node;
            tail = node;
        }

        void remove(Node* node) {
            if (node->prev) node->prev->next = node->next;
            else head = node->next;
            if (node->next) node->next->prev = node->prev;
            else tail = node->prev;
        }

        void moveToBack(Node* node) {
            if (node == tail) return;
            remove(node);
            append(node);
        }
    };

    struct Entry {
        unique_ptr<Node> node;
        string value;
    };

    size_t capacity;
    AccessOrder order;
    unordered_map<string, Entry> keys;

public:
    explicit LRUCache(size_t capacity) : capacity(capacity) {}

    string get(const string& key) {
        auto item = keys.find(key);
        if (item == keys.end()) return "-1";
        order.moveToBack(item->second.node.get());
        return item->second.value;
    }

    void set(const string& key, const string& value) {
        if (capacity == 0) return;
        auto item = keys.find(key);
        if (item != keys.end()) {
            order.moveToBack(item->second.node.get());
            item->second.value = value;
            return;
        }
        if (keys.size() == capacity) {
            auto* victim = order.head;
            auto expired = keys.find(victim->key);
            order.remove(victim);
            keys.erase(expired);
        }
        auto node = make_unique<Node>();
        node->key = key;
        auto* appended = node.get();
        keys.emplace(key, Entry{std::move(node), value});
        order.append(appended);
    }
};

void check(bool valid, const char* message) {
    if (!valid) throw runtime_error(message);
}

size_t readCount(istream& input, const char* message) {
    string token;
    check(bool(input >> token), message);
    size_t value = 0;
    const auto end = token.data() + token.size();
    const auto start = token.data() + (token.front() == '+' ? 1 : 0);
    const auto parsed = from_chars(start, end, value);
    check(parsed.ec == errc{} && parsed.ptr == end, message);
    return value;
}

void run(istream& input, bool withCount, bool checkTail) {
    LRUCache cache(readCount(input, "ожидалась неотрицательная ёмкость"));
    const auto count = withCount ? readCount(input, "ожидалось неотрицательное число запросов") : 0;
    string result;
    for (size_t i = 0; !withCount || i < count; ++i) {
        string operation, key, value;
        if (!(input >> operation)) {
            check(!withCount && input.eof(), "число запросов не совпадает с Q");
            break;
        }
        if (operation == "SET") {
            check(bool(input >> key >> value), "SET требует ключ и значение");
            cache.set(key, value);
        } else if (operation == "GET") {
            check(bool(input >> key), "GET требует ключ");
            if (!result.empty()) result += ' ';
            result += cache.get(key);
        } else {
            throw runtime_error("неизвестный запрос: " + operation);
        }
    }
    if (checkTail && withCount) {
        string extra;
        check(!(input >> extra), "число запросов не совпадает с Q");
    }
    cout << result << '\n';
}

int main(int argc, char** argv) {
    try {
        if (argc == 1) {
            cout << "Введите cap и Q, затем запросы:" << endl;
            run(cin, true, false);
        } else {
            string query;
            for (int i = 1; i < argc; ++i) {
                if (i > 1) query += ' ';
                query += argv[i];
            }
            istringstream input(query);
            const string next = argc > 2 ? argv[2] : "";
            run(input, !next.empty() && next != "SET" && next != "GET", true);
        }
    } catch (const exception& error) {
        cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
