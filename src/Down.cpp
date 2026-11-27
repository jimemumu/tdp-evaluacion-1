#include "Down.h"

// Construye el movimiento hacia abajo para un robot.
// robotSymbol: simbolo que identifica al robot.
// Retorno: Sin valor de retorno.
Down::Down(char robotSymbol)
    : Operation(robotSymbol, 'D', 1, 0) {
}

// Delega el movimiento hacia abajo en las reglas compartidas de slide.
// current: estado de origen que debe seguir intacto.
// next: buffer distinto donde escribir el sucesor.
// Retorno: true si el movimiento genera un sucesor valido.
bool Down::apply(State* current, State* next) const {
    return slide(current, next);
}