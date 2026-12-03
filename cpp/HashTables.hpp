#ifndef HASHTABLES_HPP
#define HASHTABLES_HPP

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

using HashFunc = uint64_t (*)(const std::string&);
uint64_t stringHash(const std::string& key);

enum class Probing { linear, doubleHash };

class ProbingHashTable {
    enum class State { empty, occupied, deleted };
    struct Slot {
        std::string key, value;
        State state = State::empty;
    };

    std::vector<Slot> slots;
    size_t size = 0, used = 0;
    Probing method;
    HashFunc hash;

    void occupy(size_t index, const std::string& key, const std::string& value);
    void rehash(size_t capacity);

public:
    struct Search {
        size_t index;
        bool found;
        size_t probes;
    };

    explicit ProbingHashTable(Probing method, size_t capacity = 16, HashFunc hash = stringHash);
    size_t index(const std::string& key) const;
    size_t capacity() const { return slots.size(); }
    Search find(const std::string& key) const;
    size_t insert(const std::string& key, const std::string& value);
    Search remove(const std::string& key);
    void print(std::ostream& out) const;
};

#endif
