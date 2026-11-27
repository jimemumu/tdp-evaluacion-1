#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <climits>
#include <new>
#include "State.h"

class Pool;

// Indice de configuraciones distintas con sondeo lineal; los State siguen perteneciendo a Pool.
class HashTable {
private:
    Pool* pool;
    State** entries;
    unsigned long long* hashes;
    unsigned char* flags; // 0: vacío, 1: ocupado, 2: borrado
    int capacity;
    int count;
    int deletedCount;

    bool rehash(int newCapacity);

public:
    explicit HashTable(Pool* ownerPool);
    ~HashTable();

    State* find(const State* candidate) const;
    bool contains(const State* candidate) const;
    bool insert(State* state);
    bool erase(const State* candidate);
    void clear();
    int getSize() const;
};

#endif