#include "../src/Board.h"
#include "../src/ConfigParser.h"
#include "../src/State.h"
#include "../src/Operation.h"
#include "../src/Up.h"
#include "../src/Down.h"
#include "../src/Left.h"
#include "../src/Right.h"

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
    for (int i = 0; i < board->getRobotCount(); ++i) {
        start.setPosition(i, board->getInitialPosition(i));
    }

    Up upAt('@');
    Up upOne('1');
    Down downAt('@');
    Left leftAt('@');
    Right rightAt('@');
    Right rightOne('1');
    State unused;

    assert(!downAt.apply(&start, &unused));
    assert(!leftAt.apply(&start, &unused));

    State oneMoved;
    assert(upOne.apply(&start, &oneMoved));
    assert(oneMoved.getPosition(1) == 13);
    assert(oneMoved.hasPendingSwitch('X' - 'A'));
    assert(!oneMoved.isGateOpen('X' - 'A'));
    assert(!rightOne.apply(&oneMoved, &unused));

    State passedSwitch;
    assert(rightAt.apply(&oneMoved, &passedSwitch));
    assert(passedSwitch.getPosition(0) == 24);
    assert(passedSwitch.hasPendingSwitch('X' - 'A'));
    assert(!passedSwitch.isGateOpen('X' - 'A'));

    State first;
    Operation* move = &rightAt;
    assert(move->apply(&start, &first));
    assert(first.getPosition(0) == 22);
    assert(first.hasPendingSwitch('X' - 'A'));
    assert(!rightAt.apply(&first, &unused));

    State second;
    assert(upOne.apply(&first, &second));
    assert(second.getPosition(1) == 13);
    assert(second.isGateOpen('X' - 'A'));
    assert(!second.hasPendingSwitch('X' - 'A'));

    State third;
    assert(rightAt.apply(&second, &third));
    assert(third.getPosition(0) == 24);

    State fourth;
    assert(upAt.apply(&third, &fourth));
    assert(fourth.isGoal());
    assert(fourth.getG() == 4);
    assert(fourth.getOperations() == "@R 1U @R @U");

    delete board;
    std::cout << "TestOperation: todas las pruebas pasaron\n";
    return 0;
}