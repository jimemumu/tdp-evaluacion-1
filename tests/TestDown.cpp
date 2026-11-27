#include "../src/Board.h"
#include "../src/ConfigParser.h"
#include "../src/Down.h"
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

    State atTop;
    atTop.reset(board, board->getRobotCount());
    atTop.setPosition(0, 0);
    atTop.setPosition(1, 23);

    Down moveAt('@');
    State atBottom;
    assert(moveAt.apply(&atTop, &atBottom));
    assert(atBottom.getPosition(0) == 20);
    assert(atBottom.getOperation() == "@D");

    State rejected;
    assert(!moveAt.apply(&atBottom, &rejected));

    State oneAtSwitch;
    oneAtSwitch.reset(board, board->getRobotCount());
    oneAtSwitch.setPosition(0, 20);
    oneAtSwitch.setPosition(1, 13);

    Down moveOne('1');
    State oneAtBottom;
    assert(moveOne.apply(&oneAtSwitch, &oneAtBottom));
    assert(oneAtBottom.getPosition(1) == 23);

    delete board;
    std::cout << "TestDown: todas las pruebas pasaron\n";
    return 0;
}
