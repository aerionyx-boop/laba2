#include "MySet.hpp"
#include "Data.hpp"
#include <algorithm>
#include <charconv>
#include <cstdint>
#include <iterator>
#include <limits>
#include <sstream>
#include <string_view>

template<class Integer>
Integer parseInteger(const string &text) {
    Integer value = 0;
    const auto end = text.data() + text.size();
    const auto start = text.data() + (!text.empty() && text.front() == '+');
    const auto result = from_chars(start, end, value);
    check(result.ec == errc{} && result.ptr == end &&
          !(start != text.data() && start != end && *start == '-'),
          "ожидалось целое число: " + text);
    return value;
}

uint64_t natural(const string &text) {
    const auto value = parseInteger<uint64_t>(text);
    check(value > 0, "ожидалось положительное целое число: " + text);
    return value;
}

template<class Range>
void printNumbers(const Range &numbers) {
    bool first = true;
    for (auto value : numbers) {
        if (!first) {
            cout << ", ";
        }
        cout << value;
        first = false;
    }
}

V fields(const string &line) {
    istringstream input(line);
    return V{istream_iterator<string>(input), istream_iterator<string>()};
}

string stripLabel(const string &line, const string &label) {
    const auto equals = line.find('=');
    if (equals != string::npos && fields(line.substr(0, equals)) == V{label}) {
        return line.substr(equals + 1);
    }
    return line;
}

V listFields(const string &line) {
    string values = stripLabel(line, "S");
    for (char &character : values) {
        if (string_view("{}[],").find(character) != string_view::npos) {
            character = ' ';
        }
    }
    return fields(values);
}

using Groups = vector<vector<uint64_t>>;

bool fillGroups(const vector<uint64_t> &numbers, size_t index, uint64_t target,
                       Groups &groups, vector<uint64_t> &sums) {
    if (index == numbers.size()) {
        return true;
    }
    MySet seen;
    const auto number = numbers[index];
    for (size_t group = 0; group < groups.size(); ++group) {
        const auto sum = sums[group];
        if (number > target - sum || !seen.add(to_string(sum))) {
            continue;
        }
        groups[group].push_back(number);
        sums[group] += number;
        if (fillGroups(numbers, index + 1, target, groups, sums)) {
            return true;
        }
        groups[group].pop_back();
        sums[group] = sum;
    }
    return false;
}

Groups partition(uint64_t target, vector<uint64_t> numbers) {
    uint64_t total = 0;
    for (const auto number : numbers) {
        check(number <= target, "разбиение невозможно");
        check(total <= numeric_limits<uint64_t>::max() - number, "сумма элементов слишком велика");
        total += number;
    }
    check(total != 0 && total % target == 0, "разбиение невозможно");
    sort(numbers.rbegin(), numbers.rend());
    Groups groups(total / target);
    vector<uint64_t> sums(groups.size());
    check(fillGroups(numbers, 0, target, groups, sums), "разбиение невозможно");
    return groups;
}

void runPartition(const V &arguments) {
    check(arguments.size() >= 2, "укажи целевую сумму и элементы множества");
    const auto target = natural(arguments.front());
    MySet set;
    vector<uint64_t> numbers;
    for (size_t i = 1; i < arguments.size(); ++i) {
        const auto value = natural(arguments[i]);
        if (set.add(to_string(value))) {
            numbers.push_back(value);
        }
    }
    const auto groups = partition(target, std::move(numbers));
    for (size_t i = 0; i < groups.size(); ++i) {
        if (i) {
            cout << " и ";
        }
        cout << '{';
        printNumbers(groups[i]);
        cout << '}';
    }
    cout << '\n';
}


int main(int argc, char** argv) {
    try {
        V arguments(argv + 1, argv + argc);
        if (arguments.empty()) {
            string line, target;
            cout << "Множество (например, {4, 10, 5, 1, 3, 7}): ";
            getline(cin, line);
            cout << "Сумма каждого подмножества: ";
            getline(cin, target);
            arguments = fields(target);
            check(arguments.size() == 1, "укажи одну целевую сумму");
            auto numbers = listFields(line);
            arguments.insert(arguments.end(), numbers.begin(), numbers.end());
        }
        runPartition(arguments);
    } catch (const exception& error) {
        cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
