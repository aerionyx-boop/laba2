#include "MyArray.hpp"
#include "MySet.hpp"
#include <iterator>
#include <sstream>
#include <string_view>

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

void visitSubsequences(ostream &output, Array &input, Array &current,
                              size_t start, size_t remaining) {
    if (remaining == 0) {
        output << ", {";
        for (size_t i = 0; i < current.n; ++i) {
            if (i) {
                output << ", ";
            }
            output << current.at(i);
        }
        output << '}';
        return;
    }
    MySet seen;
    for (size_t i = start; i <= input.n - remaining; ++i) {
        const auto &value = input.at(i);
        if (seen.add(value)) {
            current.append(value);
            visitSubsequences(output, input, current, i + 1, remaining - 1);
            current.erase(current.n - 1);
        }
    }
}

void writeSubsequences(ostream &output, Array &input) {
    Array current;
    output << "[{}";
    for (size_t size = 1; size <= input.n; ++size) {
        visitSubsequences(output, input, current, 0, size);
    }
    output << "]\n";
}


int main(int argc, char** argv) {
    V arguments(argv + 1, argv + argc);
    if (arguments.empty()) {
        string line;
        cout << "Массив: ";
        getline(cin, line);
        arguments = listFields(line);
    }
    Array input;
    for (const auto& value : arguments) input.append(value);
    writeSubsequences(cout, input);
}
