#ifndef OPERATION_H
#define OPERATION_H

#include <climits>
#include "State.h"

// Abstraccion de un movimiento de un robot; comparte las reglas y delega la direccion en sus hijas.
class Operation {
private:
    char robotSymbol;
    char direction;
    int rowDelta;
    int colDelta;

protected:
    Operation(char symbol, char moveDirection,
              int changeInRow, int changeInColumn);

    bool slide(State* current, State* next) const;

public:
    virtual ~Operation();

    char getRobotSymbol() const;
    char getDirection() const;

    virtual bool apply(State* current, State* next) const = 0;
};

#endif