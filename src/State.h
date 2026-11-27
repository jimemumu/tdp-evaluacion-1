#ifndef STATE_H
#define STATE_H

#include <climits>
#include <cstdint>
#include "Board.h"

class Pool;
class Heap;

// Representa una configuracion dinamica y su nodo de busqueda; no es propietario del Board ni del padre.
class State {
private:
    static const int maxRobots = 10;
    friend class Pool;
    friend class Heap;

    const Board* board;
    int robotCount;
    int positions[maxRobots];
    std::uint32_t openGates;
    std::uint32_t pendingSwitches;
    int poolSlot;
    int heapIndex;

    int g;
    unsigned long long h;
    unsigned long long f;
    int q;
    unsigned long long generationOrder;
    State* parent;
    std::string operation;

public:
    State();

    void reset(const Board* newBoard, int newRobotCount);
    void copyConfigurationFrom(const State* other);

    const Board* getBoard() const;
    int getRobotCount() const;
    int getPosition(int robotIndex) const;
    void setPosition(int robotIndex, int cellIndex);

    bool isGateOpen(int gateIndex) const;
    bool hasPendingSwitch(int gateIndex) const;
    void activateSwitch(int gateIndex);

    int getG() const;
    unsigned long long getH() const;
    unsigned long long getF() const;
    int getQ() const;
    void setScores(int newG, unsigned long long newH, int newQ);

    unsigned long long getGenerationOrder() const;
    void setGenerationOrder(unsigned long long newOrder);
    State* getParent() const;
    void setParent(State* newParent);
    std::string getOperation() const;
    void setOperation(char robotSymbol, char direction);

    bool isGoal() const;
    bool sameConfiguration(const State* other) const;
    unsigned long long configurationHash() const;
    std::string getOperations() const;
};

#endif
