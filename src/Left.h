#ifndef LEFT_H
#define LEFT_H

#include "Operation.h"

// Movimiento hacia la izquierda de un robot identificado por su simbolo.
class Left : public Operation {
public:
    explicit Left(char robotSymbol);
    bool apply(State* current, State* next) const override;
};

#endif