#include "Left.h"

// Construye el movimiento hacia la izquierda para un robot.
// robotSymbol: simbolo que identifica al robot.
// Retorno: Sin valor de retorno.
Left::Left(char robotSymbol)
    : Operation(robotSymbol, 'L', 0, -1) {
}

// Delega el movimiento hacia la izquierda en las reglas compartidas de slide.
// current: estado de origen que debe seguir intacto.
// next: buffer distinto donde escribir el sucesor.
// Retorno: true si el movimiento genera un sucesor valido.
bool Left::apply(State* current, State* next) const {
    return slide(current, next);
}