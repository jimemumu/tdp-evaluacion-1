#ifndef POOL_H
#define POOL_H

#include <new>
#include "Heap.h"
#include "HashTable.h"

// Unico propietario de los estados de busqueda; reserva bloques estables y coordina su reutilizacion segura.
class Pool {
private:
    static const int blockSize = 64;

    State** blocks;
    State** freeSlots;
    unsigned char* active;
    Heap* open;
    HashTable* all;

    int limit;
    int maxBlocks;
    int blockCount;
    int allocatedCount;
    int activeCount;
    int freeCount;
    bool ready;

    bool addBlock();
    bool reclaim(const State* protectedState);
    bool isWorse(const State* first, const State* second) const;
    void pushWorst(State** candidates, int* count, State* state) const;
    State* popWorst(State** candidates, int* count) const;

public:
    explicit Pool(int maximumStates);
    ~Pool();

    bool isReady() const;
    void attach(Heap* searchOpen, HashTable* generatedStates);
    // protectedState permanece intacto si esta reserva necesita una poda.
    State* create(const State* protectedState = nullptr);
    bool release(State* state);

    int getLimit() const;
    int getAllocatedCount() const;
    int getActiveCount() const;
    State* getStateAt(int slotIndex) const;
    int indexOf(const State* state) const;
    bool isActive(int slotIndex) const;
};

#endif
