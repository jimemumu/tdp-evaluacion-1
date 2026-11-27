#ifndef HEAP_H
#define HEAP_H

#include <climits>
#include <new>
#include "State.h"

class Pool;

// Devuelve true si first debe salir antes que second.
typedef bool (*StateLess)(const State* first, const State* second);

// Frontera ordenada de la busqueda: posee un arreglo de punteros prestados a State.
class Heap {
private:
    Pool* pool;
    State** items;
    int count;
    int capacity;
    StateLess less;

    bool grow();
    void siftUp(int index);
    void siftDown(int index);

public:
    Heap(Pool* ownerPool, StateLess comparator);
    ~Heap();

    bool push(State* state);
    State* pop();
    State* peek() const;
    bool isEmpty() const;
    int getSize() const;
    State* getAt(int index) const;
    bool higherPriority(const State* first, const State* second) const;
    bool remove(State* state);
    void reorder();
};

#endif
