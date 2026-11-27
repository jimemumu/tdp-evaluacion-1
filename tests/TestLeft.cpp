#include "../src/Board.h"
#include "../src/ConfigParser.h"
#include "../src/Left.h"
#include "../src/State.h"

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

    State before;
    before.reset(board, board->getRobotCount());
    for (int i = 0; i < board->getRobotCount(); ++i) {
        before.setPosition(i, board->getInitialPosition(i));
    }

    before.setPosition(0, 6); // @ está sobre la compuerta A
    before.activateSwitch(0);
    before.activateSwitch(0); // abre A
    before.activateSwitch(0); // primera activación para cerrarla

    assert(before.isGateOpen(0));
    assert(before.hasPendingSwitch(0));

    Left moveOne('1');
    State after;
    assert(moveOne.apply(&before, &after));
    assert(after.getPosition(1) == 7); // 1 se detiene sobre a
    assert(after.getPosition(0) == 6); // @ sigue sobre A
    assert(board->getTerrain(6) == 'A');
    assert(!after.isGateOpen(0));
    assert(!after.hasPendingSwitch(0));
    assert(after.getOperation() == "1L");

    State rejected;
    assert(!moveOne.apply(&after, &rejected));

    delete board;
    std::cout << "TestLeft: todas las pruebas pasaron\n";
    return 0;
}