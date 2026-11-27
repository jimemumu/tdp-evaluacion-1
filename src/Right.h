#ifndef RIGHT_H
#define RIGHT_H

#include "Operation.h"

// Movimiento hacia la derecha de un robot identificado por su simbolo.
class Right : public Operation {
public:
    explicit Right(char robotSymbol);
    bool apply(State* current, State* next) const override;
};

#endif