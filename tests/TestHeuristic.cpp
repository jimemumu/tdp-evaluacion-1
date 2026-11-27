#include "../src/Board.h"
#include "../src/ConfigParser.h"
#include "../src/Heuristic.h"
#include "../src/State.h"

#include <cassert>
#include <climits>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>

static Board* loadExample(const char* mode) {
    std::ofstream file("build/HeuristicCase.cfg");
    file << "[META]\n"
         << "NAME=heuristic_test\n"
         << "WIDTH=5\n"
         << "HEIGHT=5\n"
         << "INITIAL_MOMENTUM=4\n"
         << "HEURISTIC=" << mode << '\n'
         << "ORDER_POLICY=COST\n"
         << "SAFETY_TIME_SECONDS=600\n"
         << "POOL_LIMIT=400000\n"
         << "[BOARD]\n"
         << "...#*\n"
         << "....X\n"
         << "...xX\n"
         << ".....\n"
         << "@.x1.\n"
         << "[FRICTION]\n"
         << "@=0\n"
         << "1=2\n";
    file.close();

    ConfigParser parser;
    std::string error;
    Board* board = parser.load("build/HeuristicCase.cfg", &error);
    if (board == nullptr) {
        std::cerr << error << '\n';
    }
    assert(board != nullptr);
    return board;
}

int main() {
    const char* modes[3] = {"ZERO", "RAY", "CUSTOM"};
    const int expected[3] = {0, 2, 384};

    for (int i = 0; i < 3; ++i) {
        Board* board = loadExample(modes[i]);

        State state;
        state.reset(board, board->getRobotCount());
        for (int robot = 0; robot < board->getRobotCount(); ++robot) {
            state.setPosition(robot, board->getInitialPosition(robot));
        }

        Heuristic heuristic(board);
        assert(heuristic.isReady());
        assert(heuristic.isStartReachable());
        assert(heuristic.getRayDistance(20) == 2);
        assert(heuristic.getRayDistance(3) == -1);
        assert(heuristic.tieBreak(&state) == 8);
        unsigned long long estimate = 0;
        assert(heuristic.estimate(&state, &estimate));
        assert(estimate == static_cast<unsigned long long>(expected[i]));

        state.setPosition(0, board->getGoalPosition());
        assert(heuristic.estimate(&state, &estimate));
        assert(estimate == 0);

        delete board;
    }

    Board* orderBoard = loadExample("ORDEN");
    State orderedState;
    orderedState.reset(orderBoard, orderBoard->getRobotCount());
    orderedState.setGenerationOrder(42);

    Heuristic orderHeuristic(orderBoard);
    assert(orderHeuristic.isReady());
    unsigned long long estimate = 0;
    assert(orderHeuristic.estimate(&orderedState, &estimate));
    assert(estimate == 42);
    orderedState.setGenerationOrder(43);
    assert(orderHeuristic.estimate(&orderedState, &estimate));
    assert(estimate == 43);
    assert(orderHeuristic.selectMode("ZERO"));
    assert(orderHeuristic.estimate(&orderedState, &estimate));
    assert(estimate == 0);
    assert(orderHeuristic.selectMode("ORDEN"));
    assert(orderHeuristic.estimate(&orderedState, &estimate));
    assert(estimate == 43);
    orderedState.setGenerationOrder(
        static_cast<unsigned long long>(INT_MAX) + 1ULL);
    assert(orderHeuristic.estimate(&orderedState, &estimate));
    assert(estimate == static_cast<unsigned long long>(INT_MAX) + 1ULL);

    delete orderBoard;

    std::ofstream blockedFile("build/NoRayPath.cfg");
    blockedFile << "[META]\n"
                << "NAME=blocked\n"
                << "WIDTH=3\n"
                << "HEIGHT=1\n"
                << "INITIAL_MOMENTUM=1\n"
                << "HEURISTIC=RAY\n"
                << "ORDER_POLICY=COST\n"
                << "SAFETY_TIME_SECONDS=10\n"
                << "POOL_LIMIT=10\n"
                << "[BOARD]\n"
                << "@#*\n"
                << "[FRICTION]\n"
                << "@=0\n";
    blockedFile.close();

    ConfigParser parser;
    std::string error;
    Board* blocked = parser.load("build/NoRayPath.cfg", &error);
    assert(blocked != nullptr);

    Heuristic unreachable(blocked);
    assert(unreachable.isReady());
    assert(!unreachable.isStartReachable());
    assert(unreachable.getRayDistance(0) == -1);

    delete blocked;

    // Un auxiliar junto a la meta permite detener @ en un solo movimiento.
    // Mover ese auxiliar cambia CUSTOM aunque @, RAY y Manhattan no cambien.
    std::ofstream supportFile("build/SupportHeuristic.cfg");
    supportFile << "[META]\nNAME=support_test\nWIDTH=5\nHEIGHT=1\n"
                << "INITIAL_MOMENTUM=1\nHEURISTIC=CUSTOM\nORDER_POLICY=COST\n"
                << "SAFETY_TIME_SECONDS=10\nPOOL_LIMIT=100\n[BOARD]\n@..*1\n"
                << "[FRICTION]\n@=0\n1=1\n";
    supportFile.close();
    Board* supportBoard = parser.load("build/SupportHeuristic.cfg", &error);
    assert(supportBoard != nullptr);
    {
        Heuristic supportHeuristic(supportBoard);
        assert(supportHeuristic.isReady());
        State supported;
        supported.reset(supportBoard, 2);
        supported.setPosition(0, 0);
        supported.setPosition(1, 4);
        unsigned long long supportedH = 0;
        assert(supportHeuristic.estimate(&supported, &supportedH));
        assert(supportedH == 64);
        const int unchangedQ = supportHeuristic.tieBreak(&supported);

        supported.setPosition(1, 2);
        unsigned long long unsupportedH = 0;
        assert(supportHeuristic.estimate(&supported, &unsupportedH));
        assert(unsupportedH > supportedH);
        assert(supportHeuristic.tieBreak(&supported) == unchangedQ);
        assert(supportHeuristic.selectMode("RAY"));
        assert(supportHeuristic.estimate(&supported, &unsupportedH));
        assert(unsupportedH == 1);
        assert(supportHeuristic.selectMode("CUSTOM"));
        supported.setPosition(0, 3);
        assert(supportHeuristic.estimate(&supported, &unsupportedH));
        assert(unsupportedH == 0);
    }
    delete supportBoard;
    std::remove("build/SupportHeuristic.cfg");
    std::remove("build/HeuristicCase.cfg");
    std::remove("build/NoRayPath.cfg");

    std::cout << "TestHeuristic: todas las pruebas pasaron\n";
    return 0;
}
