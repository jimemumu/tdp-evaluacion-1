#include "../src/Board.h"
#include "../src/ConfigParser.h"
#include "../src/Simulator.h"
#include "../src/Solver.h"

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

    {
        Solver solver(board);
        assert(solver.isReady());
        assert(!solver.configure("INVALID", "COST"));
        assert(!solver.configure("RAY", "INVALID"));

        const char* heuristics[4] = {"ZERO", "ORDEN", "RAY", "CUSTOM"};
        const char* policies[3] = {"LEVEL", "DEPTH", "COST"};
        for (int h = 0; h < 4; ++h) {
            for (int p = 0; p < 3; ++p) {
                assert(solver.configure(heuristics[h], policies[p]));
                std::string sequence = solver.solve();
                assert(solver.getStatus() == Solver::SOLVED);
                assert(!sequence.empty());
                assert(solver.getGeneratedCount() > 0);
                assert(solver.getExpandedCount() > 0);

                Simulator simulator(board);
                assert(simulator.isReady());
                std::ostringstream output;
                assert(simulator.simulate(&sequence, &output));
                assert(output.str().find("RESULT=SOLVED") !=
                       std::string::npos);
                assert(simulator.getMoveCount() == solver.getSolutionCost());
            }
        }
    }
    delete board;

    Board* blocked = parser.load("configs/NoPath.cfg", &error);
    if (blocked == nullptr) {
        std::cerr << error << '\n';
        return 1;
    }
    {
        Solver impossible(blocked);
        assert(impossible.isReady());
        assert(impossible.solve().empty());
        assert(impossible.getStatus() == Solver::NO_SOLUTION);
        assert(impossible.getGeneratedCount() == 1);
        assert(impossible.getExpandedCount() == 0);
    }
    delete blocked;

    Board* smallPool = parser.load("configs/SmallPoolRegression.cfg", &error);
    if (smallPool == nullptr) {
        std::cerr << error << '\n';
        return 1;
    }
    {
        Solver smallPoolSolver(smallPool);
        assert(smallPoolSolver.isReady());

        // Varias podas durante una expansion no deben reciclar current.
        // Si no hay K victimas seguras, corresponde MEMORY_LIMIT.
        for (int run = 0; run < 2; ++run) {
            std::string sequence = smallPoolSolver.solve();
            if (!sequence.empty() ||
                smallPoolSolver.getStatus() != Solver::MEMORY_LIMIT) {
                std::cerr << "TestSolver: fallo de proteccion del estado "
                          << "en expansion; se esperaba MEMORY_LIMIT\n";
                return 1;
            }
        }
    }
    delete smallPool;

    Board* medium = parser.load("configs/MediumSmoke.cfg", &error);
    if (medium == nullptr) {
        std::cerr << error << '\n';
        return 1;
    }
    {
        Solver mediumSolver(medium);
        Simulator mediumSimulator(medium);
        assert(mediumSolver.isReady());
        assert(mediumSimulator.isReady());
        std::string sequence = mediumSolver.solve();
        assert(mediumSolver.getStatus() == Solver::SOLVED);
        std::ostringstream output;
        assert(mediumSimulator.simulate(&sequence, &output));
        assert(output.str().find("RESULT=SOLVED") !=
               std::string::npos);
        assert(mediumSimulator.getMoveCount() ==
               mediumSolver.getSolutionCost());
    }
    delete medium;

    Board* benchmark = parser.load("configs/MediumBenchmark.cfg", &error);
    if (benchmark == nullptr) {
        std::cerr << error << '\n';
        return 1;
    }
    {
        Solver benchmarkSolver(benchmark);
        Simulator benchmarkSimulator(benchmark);
        assert(benchmarkSolver.isReady());
        assert(benchmarkSimulator.isReady());

        assert(benchmarkSolver.configure("RAY", "COST"));
        std::string raySequence = benchmarkSolver.solve();
        assert(benchmarkSolver.getStatus() == Solver::SOLVED);
        unsigned long long rayExpanded =
            benchmarkSolver.getExpandedCount();

        assert(benchmarkSolver.configure("CUSTOM", "COST"));
        std::string customSequence = benchmarkSolver.solve();
        assert(benchmarkSolver.getStatus() == Solver::SOLVED);
        assert(benchmarkSolver.getExpandedCount() < rayExpanded);

        std::ostringstream output;
        assert(benchmarkSimulator.simulate(&customSequence, &output));
        assert(output.str().find("RESULT=SOLVED") !=
               std::string::npos);
        assert(benchmarkSimulator.getMoveCount() ==
               benchmarkSolver.getSolutionCost());
        assert(!raySequence.empty());
    }
    delete benchmark;

    Board* large = parser.load("configs/LargeBenchmark.cfg", &error);
    if (large == nullptr) {
        std::cerr << error << '\n';
        return 1;
    }
    assert(large->getHeight() > 30);
    {
        Solver largeSolver(large);
        Simulator largeSimulator(large);
        assert(largeSolver.isReady());
        assert(largeSimulator.isReady());
        std::string sequence = largeSolver.solve();
        assert(largeSolver.getStatus() == Solver::SOLVED);
        std::ostringstream output;
        assert(largeSimulator.simulate(&sequence, &output));
        assert(output.str().find("RESULT=SOLVED") !=
               std::string::npos);
        assert(largeSimulator.getMoveCount() ==
               largeSolver.getSolutionCost());
    }
    delete large;

    // Regresion LARGE: diez robots, fricciones variadas y diez grupos.
    Board* generated = parser.load("configs/GeneratedLarge01.cfg", &error);
    assert(generated != nullptr);
    {
        Solver generatedSolver(generated);
        Simulator generatedSimulator(generated);
        assert(generatedSolver.isReady());
        assert(generatedSimulator.isReady());
        for (int run = 0; run < 2; ++run) {
            const std::string sequence = generatedSolver.solve();
            assert(generatedSolver.getStatus() == Solver::SOLVED);
            assert(!sequence.empty());
            std::ostringstream output;
            assert(generatedSimulator.simulate(&sequence, &output));
            assert(output.str().find("RESULT=SOLVED") != std::string::npos);
            assert(generatedSimulator.getMoveCount() == generatedSolver.getSolutionCost());
        }
    }
    delete generated;

    std::cout << "TestSolver: todas las pruebas pasaron\n";
    return 0;
}
