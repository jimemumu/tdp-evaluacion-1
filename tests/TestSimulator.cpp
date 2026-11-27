#include "../src/Board.h"
#include "../src/ConfigParser.h"
#include "../src/Simulator.h"

#include <cassert>
#include <iostream>
#include <sstream>
#include <string>

int main() {
    ConfigParser parser;
    std::string error;
    Board* board = parser.load("configs/Example.cfg", &error);

    if (board == nullptr) {
        std::cerr << error << '\n';
        return 1;
    }

    Simulator simulator(board);
    assert(simulator.isReady());

    std::ostringstream result;
    const std::string solved = "@R 1U @R @U";
    assert(simulator.simulate(&solved, &result));
    assert(simulator.getMoveCount() == 4);
    assert(simulator.getError().empty());

    std::string text = result.str();
    assert(text.find("STEP=1 MOVE=@R DISTANCE=2") !=
           std::string::npos);
    assert(text.find("STEP=4 MOVE=@U DISTANCE=4") !=
           std::string::npos);
    assert(text.find("GATE X=OPEN PENDING=0") !=
           std::string::npos);
    assert(text.find("UNDER: @=* 1=x") !=
           std::string::npos);
    assert(text.find("GOAL=YES\nRESULT=SOLVED") !=
           std::string::npos);

    std::ostringstream badDirection;
    const std::string wrongDirection = "@X";
    assert(!simulator.simulate(&wrongDirection, &badDirection));
    assert(simulator.getError() == "direccion invalida");
    assert(simulator.getErrorPosition() == 1);

    std::ostringstream badRobot;
    const std::string wrongRobot = "2R";
    assert(!simulator.simulate(&wrongRobot, &badRobot));
    assert(simulator.getError() == "robot inexistente");

    std::ostringstream badFormat;
    const std::string wrongFormat = "@";
    assert(!simulator.simulate(&wrongFormat, &badFormat));
    assert(simulator.getError() == "operacion mal formada");

    std::ostringstream noMovement;
    const std::string impossibleMove = "@L";
    assert(!simulator.simulate(&impossibleMove, &noMovement));
    assert(simulator.getError() == "movimiento sin desplazamiento");

    std::ostringstream laterError;
    const std::string errorAfterMove = "@R @X";
    assert(!simulator.simulate(&errorAfterMove, &laterError));
    assert(simulator.getMoveCount() == 1);
    assert(simulator.getErrorPosition() == 4);

    delete board;
    std::cout << "TestSimulator: todas las pruebas pasaron\n";
    return 0;
}
