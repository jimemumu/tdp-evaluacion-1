#include "Up.h"

// Construye el movimiento hacia arriba para un robot.
// robotSymbol: simbolo que identifica al robot.
// Retorno: Sin valor de retorno.
Up::Up(char robotSymbol)
    : Operation(robotSymbol, 'U', -1, 0) {
}

// Delega el movimiento hacia arriba en las reglas compartidas de slide.
// current: estado de origen que debe seguir intacto.
// next: buffer distinto donde escribir el sucesor.
// Retorno: true si el movimiento genera un sucesor valido.
bool Up::apply(State* current, State* next) const {
    return slide(current, next);
}