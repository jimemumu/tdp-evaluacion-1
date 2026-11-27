#ifndef SOLVER_H
#define SOLVER_H

#include <chrono>
#include <cstring>
#include <new>
#include "Pool.h"
#include "Heuristic.h"
#include "Up.h"
#include "Down.h"
#include "Left.h"
#include "Right.h"

// Coordina la busqueda heuristica A*, sus operaciones, estructuras, limites y resultado.
class Solver {
public:
    enum Status {
        NOT_RUN,
        SOLVED,
        NO_SOLUTION,
        TIME_LIMIT,
        MEMORY_LIMIT,
        ERROR_CONFIG
    };

private:
    Board* board;
    Pool* pool;
    Heap* open;
    HashTable* all;
    Operation** operations;
    int operationCount;
    Heuristic* heuristic;

    std::string heuristicName;
    std::string policyName;
    Status status;
    unsigned long long generatedCount;
    unsigned long long expandedCount;
    int solutionCost;
    double elapsedSeconds;
    bool ready;

    void clearSearch();

    static bool lessLevel(const State* first, const State* second);
    static bool lessDepth(const State* first, const State* second);
    static bool lessCost(const State* first, const State* second);

public:
    explicit Solver(Board* sourceBoard);
    ~Solver();

    bool isReady() const;
    bool configure(const char* selectedHeuristic,
                   const char* selectedPolicy);
    std::string solve();

    Status getStatus() const;
    unsigned long long getGeneratedCount() const;
    unsigned long long getExpandedCount() const;
    int getSolutionCost() const;
    double getElapsedSeconds() const;
};

#endif
