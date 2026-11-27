#ifndef UP_H
#define UP_H

#include "Operation.h"

// Movimiento hacia arriba de un robot identificado por su simbolo.
class Up : public Operation {
public:
    explicit Up(char robotSymbol);
    bool apply(State* current, State* next) const override;
};

#endif