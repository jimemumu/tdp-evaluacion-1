#include "Right.h"

// Construye el movimiento hacia la derecha para un robot.
// robotSymbol: simbolo que identifica al robot.
// Retorno: Sin valor de retorno.
Right::Right(char robotSymbol)
    : Operation(robotSymbol, 'R', 0, 1) {
}

// Delega el movimiento hacia la derecha en las reglas compartidas de slide.
// current: estado de origen que debe seguir intacto.
// next: buffer distinto donde escribir el sucesor.
// Retorno: true si el movimiento genera un sucesor valido.
bool Right::apply(State* current, State* next) const {
    return slide(current, next);
}