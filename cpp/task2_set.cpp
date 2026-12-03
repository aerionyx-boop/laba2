#include "MySet.hpp"
#include "json.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <unistd.h>

using Sets = map<string, V>;

Sets decodeSets(const string &text) {
#ifdef LAB_NLOHMANN
    const auto value = nlohmann::json::parse(text);
    if (value.is_array()) return {{"default", value.get<V>()}};
    check(value.is_object(), "ожидался JSON-объект с множествами");
    return value.get<Sets>();
#else
    json::Reader reader{text};
    Sets result;
    reader.ws();
    if (reader.i < text.size() && text[reader.i] == '[') {
        result.emplace("default", reader.arr());
    } else {
        reader.need('{');
        if (!reader.take('}')) {
            do {
                auto name = reader.str();
                reader.need(':');
                auto values = reader.arr();
                check(result.emplace(std::move(name), std::move(values)).second, "повтор имени множества");
            } while (reader.take(','));
            reader.need('}');
        }
    }
    reader.ws();
    check(reader.i == text.size(), "лишние данные после JSON");
    return result;
#endif
}

string encodeSets(const Sets &sets) {
    string result = "{";
    bool first = true;
    for (const auto &[name, values] : sets) {
        if (!first) {
            result += ',';
        }
        result += "\n  " + json::quote(name) + ": " + json::array(values);
        first = false;
    }
    return result + "\n}";
}

void saveSets(const std::filesystem::path &path, const Sets &sets) {
    string temporary = (path.parent_path() / ".lab2-set-XXXXXX").string();
    const int descriptor = mkstemp(temporary.data());
    check(descriptor >= 0, "не удалось создать временный файл");
    close(descriptor);
    try {
        ofstream output(temporary, ios::binary);
        output << encodeSets(sets) << '\n';
        output.close();
        check(bool(output), "не удалось записать множество");
        std::filesystem::rename(temporary, path);
    } catch (...) {
        error_code ignored;
        std::filesystem::remove(temporary, ignored);
        throw;
    }
}

V sortedSetValues(const MySet &set) {
    auto values = set.getData();
    sort(values.begin(), values.end());
    return values;
}

string setQuery(const string &path, const string &query) {
    istringstream inputQuery(query);
    string operation, name, key, token;
    check(bool(inputQuery >> operation >> name), "ожидается команда и имя множества");
    if (operation == "PRINT") {
        check(!(inputQuery >> token), "ожидается PRINT имя");
    } else {
        check(operation == "SETADD" || operation == "SETDEL" || operation == "SET_AT",
              "ожидается SETADD, SETDEL, SET_AT или PRINT");
        if (inputQuery >> key) {
            while (inputQuery >> token) {
                key += ' ' + token;
            }
        } else {
            key = std::move(name);
            name = "default";
        }
    }

    Sets sets;
    ifstream input(path, ios::binary);
    if (input) {
        const string data{istreambuf_iterator<char>(input), istreambuf_iterator<char>()};
        check(!input.bad(), "не удалось прочитать файл множеств");
        sets = decodeSets(data);
    } else {
        check(!std::filesystem::exists(path), "не удалось открыть файл множеств");
    }

    MySet set;
    const auto found = sets.find(name);
    if (found != sets.end()) {
        for (const auto &value : found->second) {
            set.add(value);
        }
    }
    if (operation == "PRINT") {
        check(found != sets.end(), "множество не найдено: " + name);
        const auto values = sortedSetValues(set);
        string result = name + ": { ";
        for (const auto& value : values) result += value + ' ';
        return result + "} (size " + to_string(values.size()) + ')';
    }
    if (operation == "SET_AT") {
        return set.contains(key) ? "-> TRUE" : "-> FALSE";
    }
    const bool changed = operation == "SETADD" ? set.add(key) : set.remove(key);
    if (changed) {
        sets[name] = sortedSetValues(set);
        saveSets(path, sets);
    }
    if (changed) return "-> " + key;
    if (operation == "SETADD") return "-> " + key + " already in set";
    return "-> ERROR: " + key + " not in set";
}

void runSet(const V &arguments) {
    string path = "sets.json", query;
    for (size_t i = 0; i < arguments.size();) {
        const auto &option = arguments[i++];
        check(i < arguments.size(), "ожидается значение для " + option);
        if (option == "--file") {
            path = arguments[i++];
        } else if (option == "--query") {
            query = arguments[i++];
        } else {
            throw runtime_error("неизвестный аргумент: " + option);
        }
    }
    check(!path.empty() && !query.empty(), "укажи --file и --query");
    cout << setQuery(path, query) << '\n';
}


int main(int argc, char** argv) {
    try {
        runSet(V(argv + 1, argv + argc));
    } catch (const exception& error) {
        cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
