#ifndef HEURISTIC_H
#define HEURISTIC_H

#include <cstring>
#include <cstddef>
#include <new>
#include "State.h"

// Precalcula distancias de rayos y selecciona la funcion que estima la prioridad restante.
class Heuristic {
private:
    typedef bool (Heuristic::*EstimateMethod)(
        const State*, unsigned long long*) const;
    typedef bool (Heuristic::*PrepareMethod)();

    const Board* board;
    int* rayDistances;
    int* supportDistances;
    int* workQueue;
    int* workDistances;
    unsigned int* visited;
    mutable unsigned int visitSerial;
    int cellCount;
    EstimateMethod selectedMethod;
    bool customReady;
    bool ready;

    bool buildRayDistances();
    bool prepareCustom();
    void clearCustom();
    bool buildSupportDistances();
    int targetRouteDistance(const State* state) const;
    int slideProjected(const State* state, int robotIndex,
                       int source, int directionIndex) const;
    bool estimateZero(const State* state,
                      unsigned long long* value) const;
    bool estimateOrder(const State* state,
                       unsigned long long* value) const;
    bool estimateRay(const State* state,
                     unsigned long long* value) const;
    bool estimateCustom(const State* state,
                        unsigned long long* value) const;

public:
    explicit Heuristic(const Board* sourceBoard);
    ~Heuristic();

    bool isReady() const;
    bool selectMode(const char* mode);
    bool isStartReachable() const;
    bool estimate(const State* state,
                  unsigned long long* value) const;
    int tieBreak(const State* state) const;
    int getRayDistance(int cellIndex) const;
};

#endif
