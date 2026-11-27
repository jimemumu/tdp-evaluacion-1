#include "../src/Board.h"
#include "../src/ConfigParser.h"
#include "../src/State.h"
#include "../src/Up.h"

#include <cassert>
#include <iostream>
#include <string>

int main() {
    ConfigParser parser;
    std::string error;
    Board* board = parser.load("configs/GateUnderRobot.cfg", &error);
    if (board == nullptr) {
        std::cerr << error << '\n';
        return 1;
    }

    State closed;
    closed.reset(board, board->getRobotCount());
    for (int i = 0; i < board->getRobotCount(); ++i) {
        closed.setPosition(i, board->getInitialPosition(i));
    }
    closed.setPosition(0, 6); // @ está sobre A, que está cerrada
    assert(!closed.isGateOpen(0));

    Up moveAt('@');
    State after;
    assert(moveAt.apply(&closed, &after));
    assert(after.getPosition(0) == 1);
    assert(!after.isGateOpen(0));
    assert(after.getOperation() == "@U");

    State rejected;
    assert(!moveAt.apply(&after, &rejected));

    delete board;
    std::cout << "TestUp: todas las pruebas pasaron\n";
    return 0;
}