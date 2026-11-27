#include "../src/HashTable.h"
#include "../src/State.h"

#include <cassert>
#include <iostream>

int main() {
    State states[100];
    for (int i = 0; i < 100; ++i) {
        states[i].reset(nullptr, 1);
        states[i].setPosition(0, i);
    }

    int firstAtBucket[32];
    for (int i = 0; i < 32; ++i) {
        firstAtBucket[i] = -1;
    }

    int collisionA = -1;
    int collisionB = -1;
    for (int i = 0; i < 100; ++i) {
        int bucket = static_cast<int>(
            states[i].configurationHash() % 32ULL);
        if (firstAtBucket[bucket] == -1) {
            firstAtBucket[bucket] = i;
        } else if (collisionA == -1) {
            collisionA = firstAtBucket[bucket];
            collisionB = i;
        }
    }
    assert(collisionA >= 0 && collisionB >= 0);

    HashTable table(nullptr);
    assert(table.insert(&states[collisionA]));
    assert(table.insert(&states[collisionB]));
    assert(table.find(&states[collisionA]) == &states[collisionA]);
    assert(table.find(&states[collisionB]) == &states[collisionB]);

    for (int i = 0; i < 100; ++i) {
        if (i != collisionA && i != collisionB) {
            assert(table.insert(&states[i]));
        }
    }
    assert(table.getSize() == 100);

    State duplicate;
    duplicate.reset(nullptr, 1);
    duplicate.setPosition(0, collisionA);
    duplicate.setScores(9, 8, 7);
    assert(table.find(&duplicate) == &states[collisionA]);
    assert(!table.insert(&duplicate));

    State different;
    different.reset(nullptr, 1);
    different.setPosition(0, collisionA);
    different.activateSwitch(0);
    assert(!table.contains(&different));
    assert(table.insert(&different));

    assert(table.erase(&states[collisionA]));
    assert(!table.contains(&states[collisionA]));
    assert(table.contains(&states[collisionB]));
    assert(table.insert(&duplicate));
    assert(table.find(&states[collisionA]) == &duplicate);

    table.clear();
    assert(table.getSize() == 0);
    assert(table.find(&duplicate) == nullptr);

    std::cout << "TestHashTable: todas las pruebas pasaron\n";
    return 0;
}