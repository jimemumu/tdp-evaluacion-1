#include "../src/State.h"

#include <cassert>
#include <iostream>

int main() {
    State first;
    State second;

    first.reset(nullptr, 2);
    second.reset(nullptr, 2);
    first.setPosition(0, 0);
    first.setPosition(1, 3);
    second.setPosition(0, 0);
    second.setPosition(1, 3);

    second.setScores(4, 5, 9);
    assert(first.sameConfiguration(&second));
    assert(first.configurationHash() == second.configurationHash());

    const int xGroup = 'X' - 'A';

    first.activateSwitch(xGroup);
    assert(first.hasPendingSwitch(xGroup));
    assert(!first.isGateOpen(xGroup));
    assert(!first.sameConfiguration(&second));

    first.activateSwitch(xGroup);
    assert(!first.hasPendingSwitch(xGroup));
    assert(first.isGateOpen(xGroup));

    first.activateSwitch(xGroup);
    assert(first.hasPendingSwitch(xGroup));
    assert(first.isGateOpen(xGroup));

    first.activateSwitch(xGroup);
    assert(!first.hasPendingSwitch(xGroup));
    assert(!first.isGateOpen(xGroup));
    assert(first.sameConfiguration(&second));
    assert(first.configurationHash() == second.configurationHash());

    State moveOne;
    moveOne.reset(nullptr, 2);
    moveOne.copyConfigurationFrom(&first);
    moveOne.setParent(&first);
    moveOne.setOperation('@', 'R');

    State moveTwo;
    moveTwo.reset(nullptr, 2);
    moveTwo.copyConfigurationFrom(&moveOne);
    moveTwo.setParent(&moveOne);
    moveTwo.setOperation('1', 'U');

    assert(moveTwo.getOperations() == "@R 1U");
    assert(!moveTwo.isGoal());

    std::cout << "TestState: todas las pruebas pasaron\n";
    return 0;
}