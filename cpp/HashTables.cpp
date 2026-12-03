#include "HashTables.hpp"
#include <ostream>
#include <stdexcept>
#include <utility>

using namespace std;

uint64_t stringHash(const string& key) {
    uint64_t hash = 14695981039346656037ULL;
    for (unsigned char byte : key) {
        hash ^= byte;
        hash *= 1099511628211ULL;
    }
    return hash;
}

static uint64_t secondaryHash(const string& key) {
    uint64_t hash = 0;
    for (auto i = key.rbegin(); i != key.rend(); ++i)
        hash = hash * 131 + static_cast<unsigned char>(*i);
    return hash;
}

ProbingHashTable::ProbingHashTable(Probing method, size_t capacity, HashFunc hash)
    : slots(capacity), method(method), hash(hash) {
    if (capacity < 2 || (capacity & (capacity - 1)) != 0)
        throw invalid_argument("ёмкость должна быть степенью двойки");
}

size_t ProbingHashTable::index(const string& key) const { return hash(key) % slots.size(); }

ProbingHashTable::Search ProbingHashTable::find(const string& key) const {
    const size_t mask = slots.size() - 1;
    size_t position = index(key), firstDeleted = slots.size();
    const size_t step = method == Probing::linear ? 1 : (secondaryHash(key) & mask) | 1;
    for (size_t probes = 1; probes <= slots.size(); ++probes) {
        const auto& slot = slots[position];
        if (slot.state == State::empty)
            return {firstDeleted == slots.size() ? position : firstDeleted, false, probes};
        if (slot.state == State::occupied && slot.key == key)
            return {position, true, probes};
        if (slot.state == State::deleted && firstDeleted == slots.size()) firstDeleted = position;
        position = (position + step) & mask;
    }
    return {firstDeleted, false, slots.size()};
}

void ProbingHashTable::occupy(size_t index, const string& key, const string& value) {
    auto& slot = slots[index];
    if (slot.state == State::empty) ++used;
    slot = {key, value, State::occupied};
    ++size;
}

void ProbingHashTable::rehash(size_t capacity) {
    ProbingHashTable next(method, capacity, hash);
    for (const auto& slot : slots)
        if (slot.state == State::occupied)
            next.occupy(next.find(slot.key).index, slot.key, slot.value);
    *this = std::move(next);
}

size_t ProbingHashTable::insert(const string& key, const string& value) {
    auto result = find(key);
    size_t probes = result.probes;
    if (result.found) {
        slots[result.index].value = value;
        return probes;
    }
    const auto capacity = slots.size();
    const bool grow = size + 1 > capacity * 3 / 4;
    const bool compact = used + 1 > capacity - capacity / 8 &&
                         slots[result.index].state == State::empty;
    if (grow || compact) {
        rehash(grow ? capacity * 2 : capacity);
        result = find(key);
        probes += result.probes;
    }
    occupy(result.index, key, value);
    return probes;
}

ProbingHashTable::Search ProbingHashTable::remove(const string& key) {
    const auto result = find(key);
    if (result.found) {
        slots[result.index] = {"", "", State::deleted};
        --size;
    }
    return result;
}

void ProbingHashTable::print(ostream& out) const {
    for (size_t i = 0; i < slots.size(); ++i) {
        const auto& slot = slots[i];
        out << '[' << i << ']';
        if (slot.state == State::occupied) out << " -> (" << slot.key << ": " << slot.value << ')';
        out << '\n';
    }
}
