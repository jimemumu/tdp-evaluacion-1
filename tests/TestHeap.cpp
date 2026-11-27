#include "../src/Heap.h"
#include "../src/State.h"

#include <cassert>
#include <iostream>

bool lowerScore(const State* first, const State* second) {
    if (first->getF() != second->getF()) {
        return first->getF() < second->getF();
    }
    return first->getGenerationOrder() <
           second->getGenerationOrder();
}

int main() {
    Heap heap(nullptr, lowerScore);
    assert(heap.isEmpty());
    assert(heap.pop() == nullptr);
    assert(!heap.push(nullptr));

    State states[70];
    for (int i = 0; i < 70; ++i) {
        states[i].setScores(70 - i, 0, 0);
        states[i].setGenerationOrder(i);
        assert(heap.push(&states[i]));
    }

    assert(heap.getSize() == 70);
    assert(heap.peek() == &states[69]);

    for (int i = 69; i >= 0; --i) {
        assert(heap.pop() == &states[i]);
    }
    assert(heap.isEmpty());
    assert(heap.peek() == nullptr);

    State first;
    State second;
    State third;
    first.setScores(5, 0, 0);
    second.setScores(6, 0, 0);
    third.setScores(7, 0, 0);

    assert(heap.push(&first));
    assert(heap.push(&second));
    assert(heap.push(&third));

    third.setScores(1, 0, 0);
    heap.reorder();
    assert(!heap.push(&third));
    assert(heap.remove(&second));
    assert(!heap.remove(&second));
    assert(heap.pop() == &third);
    assert(heap.pop() == &first);
    assert(heap.isEmpty());

    for (int i = 0; i < 5; ++i) {
        assert(heap.push(&states[i]));
    }

    assert(heap.getAt(0) == &states[4]);
    assert(heap.higherPriority(&states[4], &states[0]));
    assert(heap.remove(&states[1]));
    assert(!heap.remove(&states[1]));
    assert(heap.getSize() == 4);

    assert(heap.pop() == &states[4]);
    assert(heap.pop() == &states[3]);
    assert(heap.pop() == &states[2]);
    assert(heap.pop() == &states[0]);

    std::cout << "TestHeap: todas las pruebas pasaron\n";
    return 0;
}
