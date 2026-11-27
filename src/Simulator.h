#ifndef SIMULATOR_H
#define SIMULATOR_H

#include <cctype>
#include <new>
#include <ostream>
#include "Up.h"
#include "Down.h"
#include "Left.h"
#include "Right.h"

// Reproduce una cadena de movimientos sin buscar y muestra la evolucion de la partida.
class Simulator {
private:
    const Board* board;
    Operation** operations;
    int operationCount;
    State* current;
    State* buffer;
    std::string error;
    int errorPosition;
    int moveCount;
    bool ready;

    Operation* findOperation(char robotSymbol, char direction) const;
    void printState(std::ostream* output, const State* state,
                    int step, const char* move, int distance) const;
    void setError(std::ostream* output, int position, const char* cause);

public:
    explicit Simulator(const Board* sourceBoard);
    ~Simulator();

    bool isReady() const;
    bool simulate(const std::string* sequence, std::ostream* output);
    std::string getError() const;
    int getErrorPosition() const;
    int getMoveCount() const;
};

#endif
