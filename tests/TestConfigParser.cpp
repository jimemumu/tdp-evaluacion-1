#include "../src/ConfigParser.h"
#include "../src/Board.h"

#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>

static void expectInvalid(ConfigParser* parser,
                          const std::string* contents,
                          const char* expectedCause) {
    const char* path = "build/InvalidConfig.cfg";
    {
        std::ofstream file(path);
        file << *contents;
    }

    std::string error;
    Board* rejected = parser->load(path, &error);
    assert(rejected == nullptr);
    assert(error.find(expectedCause) != std::string::npos);
    std::remove(path);
}

int main() {
    ConfigParser parser;
    std::string error;
    Board* board = parser.load("configs/Example.cfg", &error);

    if (board == nullptr) {
        std::cerr << error << '\n';
        return 1;
    }

    assert(error.empty());
    assert(board->getName() == "interruptores_enlazados");
    assert(board->getWidth() == 5);
    assert(board->getHeight() == 5);
    assert(board->getInitialMomentum() == 4);
    assert(board->getGoalPosition() == 4);
    assert(board->getRobotCount() == 2);
    assert(board->getRobotSymbol(0) == '@');
    assert(board->getRobotSymbol(1) == '1');
    assert(board->getInitialPosition(0) == 20);
    assert(board->getInitialPosition(1) == 23);
    assert(board->getFriction(0) == 0);
    assert(board->getFriction(1) == 2);
    assert(board->getTerrain(20) == '.');
    assert(board->getTerrain(22) == 'x');
    assert(board->getGateCellCount() == 2);
    assert(board->getSwitchCellCount() == 2);
    delete board;

    {
        std::ofstream invalid("build/InvalidConfig.cfg");
        invalid << "[META]\n"
                << "NAME=ejemplo\n"
                << "WIDTH=5\n"
                << "WIDTH=6\n";
    }

    Board* rejected = parser.load("build/InvalidConfig.cfg", &error);
    assert(rejected == nullptr);
    assert(error.find("META, linea 4") != std::string::npos);
    std::remove("build/InvalidConfig.cfg");

    const std::string valid =
        "[META]\n"
        "NAME=parser_case\n"
        "WIDTH=3\n"
        "HEIGHT=2\n"
        "INITIAL_MOMENTUM=2\n"
        "HEURISTIC=RAY\n"
        "ORDER_POLICY=COST\n"
        "SAFETY_TIME_SECONDS=10\n"
        "POOL_LIMIT=20\n"
        "[BOARD]\n"
        "@.*\n"
        "aA1\n"
        "[FRICTION]\n"
        "@=0\n"
        "1=1\n";

    std::string changed = valid;
    changed.replace(changed.find("POOL_LIMIT=20\n"), 14, "");
    expectInvalid(&parser, &changed, "falta la clave POOL_LIMIT");

    changed = valid;
    changed.replace(changed.find("POOL_LIMIT=20\n"), 14,
                    "EXTRA=1\nPOOL_LIMIT=20\n");
    expectInvalid(&parser, &changed, "clave desconocida");

    changed = valid;
    changed.replace(changed.find("WIDTH=3"), 7, "WIDTH=2147483647");
    expectInvalid(&parser, &changed, "excede el limite entero");

    changed = valid;
    changed.replace(changed.find("aA1"), 3, "bA1");
    expectInvalid(&parser, &changed, "grupo sin pareja");

    changed = valid;
    changed.replace(changed.find("@.*"), 3, "@@*");
    expectInvalid(&parser, &changed, "robot @ repetido");

    changed = valid;
    changed.replace(changed.find("1=1\n"), 4, "");
    expectInvalid(&parser, &changed, "faltan fricciones");

    changed = valid;
    changed.replace(changed.find("1=1\n"), 4, "2=1\n");
    expectInvalid(&parser, &changed, "se esperaba el robot 1");

    std::cout << "TestConfigParser: todas las pruebas pasaron\n";
    return 0;
}
