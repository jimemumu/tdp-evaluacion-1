#ifndef DOWN_H
#define DOWN_H

#include "Operation.h"

// Movimiento hacia abajo de un robot identificado por su simbolo.
class Down : public Operation {
public:
    explicit Down(char robotSymbol);
    bool apply(State* current, State* next) const override;
};

#endif