#include "HashTables.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <algorithm>
#include <array>
#include <unordered_set>

using namespace std;

using Clock = chrono::steady_clock;

struct Measurement {
    double probes;
    double nanoseconds;
};

template<class Operation>
Measurement measure(size_t count, Operation operation) {
    size_t probes = 0;
    const auto start = Clock::now();
    for (size_t i = 0; i < count; ++i) probes += operation(i);
    const auto elapsed = chrono::duration<double, nano>(Clock::now() - start).count();
    return {double(probes) / count, elapsed / count};
}

void demo() {
    cout << "=== Демонстрация (8 ячеек) ===\n";
    for (auto method : {Probing::linear, Probing::doubleHash}) {
        ProbingHashTable table(method, 8, [](const string&) -> uint64_t { return 0; });
        cout << (method == Probing::linear ? "Линейное пробирование" : "Двойное хеширование") << '\n';
        for (const string key : {"a", "b", "c"}) table.insert(key, key);
        table.print(cout);
        table.remove("a");
        cout << "После удаления a: поиск c -> " << (table.find("c").found ? "найден" : "не найден") << '\n';
    }
}

constexpr size_t capacity = 4096;
constexpr size_t repeats = 7;

vector<string> makeKeys() {
    uint64_t state = 1;
    unordered_set<string> unique;
    vector<string> keys;
    while (keys.size() < capacity * 2) {
        state = state * 48271 % 2147483647;
        const auto text = to_string(state % 1000000);
        const string key = string(6 - text.size(), '0') + text;
        if (unique.insert(key).second) keys.push_back(key);
    }
    return keys;
}

using Measurements = array<Measurement, 4>;

Measurements measureOperations(Probing method, const vector<string>& keys, size_t count) {
    array<array<double, repeats>, 4> timings{};
    Measurements result{};
    for (size_t trial = 0; trial < repeats; ++trial) {
        ProbingHashTable table(method, capacity);
        result = {
            measure(count, [&](size_t i) { return table.insert(keys[i], keys[i]); }),
            measure(count, [&](size_t i) { return table.find(keys[i]).probes; }),
            measure(count, [&](size_t i) { return table.find(keys[capacity + i]).probes; }),
            measure(count, [&](size_t i) { return table.remove(keys[i]).probes; }),
        };
        for (size_t op = 0; op < result.size(); ++op) timings[op][trial] = result[op].nanoseconds;
    }
    for (size_t op = 0; op < result.size(); ++op) {
        sort(timings[op].begin(), timings[op].end());
        result[op].nanoseconds = timings[op][repeats / 2];
    }
    return result;
}

void analysis() {
    const auto keys = makeKeys();
    cout << "\n=== Эмпирический анализ ===\n";
    cout << "Числа для каждой операции: среднее число проб / нс на операцию (медиана "
         << repeats << " замеров).\n";
    cout << fixed << setprecision(2);
    for (size_t percent : {25, 50, 75}) {
        const size_t count = capacity * percent / 100;
        cout << "Заполнение " << percent << "% (" << count << " / " << capacity << ")\n";
        for (auto method : {Probing::linear, Probing::doubleHash}) {
            const auto [insert, hit, miss, remove] = measureOperations(method, keys, count);
            cout << (method == Probing::linear ? "Линейное пробирование" : "Двойное хеширование")
                 << ": вставка " << insert.probes << " / " << insert.nanoseconds
                 << ", попадание " << hit.probes << " / " << hit.nanoseconds
                 << ", промах " << miss.probes << " / " << miss.nanoseconds
                 << ", удаление " << remove.probes << " / " << remove.nanoseconds << '\n';
        }
    }
}

int main() {
    demo();
    analysis();
}
