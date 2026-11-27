#include "../src/Board.h"
#include "../src/ConfigParser.h"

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

    assert(board->getCellCount() == 25);
    assert(board->getTerrain(3) == '#');
    assert(board->getTerrain(4) == '*');
    assert(board->getTerrain(9) == 'X');
    assert(board->getTerrain(13) == 'x');
    assert(board->getTerrain(20) == '.');
    assert(board->getTerrain(23) == '.');
    assert(board->getTerrain(-1) == '#');
    assert(board->getTerrain(25) == '#');

    assert(board->getRobotIndex('@') == 0);
    assert(board->getRobotIndex('1') == 1);
    assert(board->getRobotIndex('2') == -1);
    assert(board->getGateGroupCount() == 1);
    assert(board->hasGateGroup('X' - 'A'));
    assert(board->hasSwitchGroup('X' - 'A'));
    assert(!board->hasGateGroup('A' - 'A'));

    assert(board->getSafetyTimeSeconds() == 600);
    assert(board->getPoolLimit() == 400000);
    assert(board->getHeuristicName() == "RAY");
    assert(board->getOrderPolicyName() == "COST");

    delete board;
    std::cout << "TestBoard: todas las pruebas pasaron\n";
    return 0;
}