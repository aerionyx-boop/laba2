#ifndef MYSET_HPP
#define MYSET_HPP
#include "MyHashTable.hpp"

using namespace std;

class MySet {
private:
    MyHashTable table;

public:
    bool add(const string& val);
    bool remove(const string& val);
    bool contains(const string& val) const;
    int getSize() const;
    void print() const;
    vector<string> getData() const;
};
#endif
