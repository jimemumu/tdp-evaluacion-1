#include "../src/Board.h"
#include "../src/ConfigParser.h"
#include "../src/Right.h"
#include "../src/State.h"

#include <cassert>
#include <iostream>
#include <string>

int main() {
    ConfigParser parser;
    std::string error;
    Board* board = parser.load("configs/Example.cfg", &error);
    if (board == nullptr) {
        std::cerr << error << '\n';
        return 1;
    }

    State start;
    start.reset(board, board->getRobotCount());
    start.setPosition(0, 20);
    start.setPosition(1, 23);

    Right moveAt('@');
    State stopped;
    assert(moveAt.apply(&start, &stopped));
    assert(stopped.getPosition(0) == 22);
    assert(stopped.hasPendingSwitch('X' - 'A'));

    State nearGate;
    nearGate.reset(board, board->getRobotCount());
    nearGate.setPosition(0, 20);
    nearGate.setPosition(1, 13);

    Right moveOne('1');
    State blocked;
    assert(!moveOne.apply(&nearGate, &blocked));

    nearGate.activateSwitch('X' - 'A');
    nearGate.activateSwitch('X' - 'A');
    assert(nearGate.isGateOpen('X' - 'A'));

    State onGate;
    assert(moveOne.apply(&nearGate, &onGate));
    assert(onGate.getPosition(1) == 14);
    assert(board->getTerrain(14) == 'X');
    assert(onGate.isGateOpen('X' - 'A'));
    assert(onGate.getOperation() == "1R");

    delete board;
    std::cout << "TestRight: todas las pruebas pasaron\n";
    return 0;
}