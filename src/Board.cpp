#include "Board.h"

// Inicializa un tablero vacio que completara ConfigParser.
// Retorno: Sin valor de retorno.
Board::Board()
    : name(),
      width(0),
      height(0),
      initialMomentum(0),
      goalPosition(-1),
      robotCount(0),
      terrain(),
      gateGroupCount(0),
      gateCellCount(0),
      switchCellCount(0),
      safetyTimeSeconds(0),
      poolLimit(0),
      heuristicName(),
      orderPolicyName() {
    for (int i = 0; i < maxRobots; ++i) {
        robotSymbols[i] = '\0';
        initialPositions[i] = -1;
        frictions[i] = 0;
    }

    for (int i = 0; i < 26; ++i) {
        gateGroups[i] = false;
        switchGroups[i] = false;
    }
}

// Consulta el nombre de la instancia.
// Retorno: Nombre validado en META.
std::string Board::getName() const {
    return name;
}

// Consulta el ancho.
// Retorno: Numero de columnas.
int Board::getWidth() const {
    return width;
}

// Consulta la altura.
// Retorno: Numero de filas.
int Board::getHeight() const {
    return height;
}

// Consulta el total de celdas, con dimensiones ya validadas.
// Retorno: WIDTH por HEIGHT.
int Board::getCellCount() const {
    return width * height;
}

// Consulta el momento que recibe cada movimiento.
// Retorno: Entero positivo M.
int Board::getInitialMomentum() const {
    return initialMomentum;
}

// Consulta la meta.
// Retorno: Indice lineal de la celda con *.
int Board::getGoalPosition() const {
    return goalPosition;
}

// Consulta cuantos robots contiene el tablero.
// Retorno: Cantidad entre uno y diez.
int Board::getRobotCount() const {
    return robotCount;
}

// Consulta el simbolo de un robot.
// robotIndex: indice interno del robot, con @ en cero.
// Retorno: Simbolo, o caracter nulo si el indice es invalido.
char Board::getRobotSymbol(int robotIndex) const {
    if (robotIndex < 0 || robotIndex >= robotCount) {
        return '\0';
    }
    return robotSymbols[robotIndex];
}

// Consulta donde comienza un robot.
// robotIndex: indice interno del robot, con @ en cero.
// Retorno: Indice de celda, o -1 para un robot invalido.
int Board::getInitialPosition(int robotIndex) const {
    if (robotIndex < 0 || robotIndex >= robotCount) {
        return -1;
    }
    return initialPositions[robotIndex];
}

// Consulta la friccion de un robot.
// robotIndex: indice interno del robot, con @ en cero.
// Retorno: Coeficiente, o -1 para un indice invalido.
int Board::getFriction(int robotIndex) const {
    if (robotIndex < 0 || robotIndex >= robotCount) {
        return -1;
    }
    return frictions[robotIndex];
}

// Busca un robot por su simbolo.
// robotSymbol: simbolo que identifica al robot.
// Retorno: Indice interno, o -1 si no existe.
int Board::getRobotIndex(char robotSymbol) const {
    for (int i = 0; i < robotCount; ++i) {
        if (robotSymbols[i] == robotSymbol) {
            return i;
        }
    }
    return -1;
}

// Consulta el terreno fijo bajo los robots.
// cellIndex: indice lineal de celda.
// Retorno: Caracter de terreno; # para un indice fuera del tablero.
char Board::getTerrain(int cellIndex) const {
    if (cellIndex < 0 ||
        static_cast<std::string::size_type>(cellIndex) >= terrain.size()) {
        return '#';
    }
    return terrain[static_cast<std::string::size_type>(cellIndex)];
}

// Consulta si existe un grupo de compuertas.
// groupIndex: letra del grupo entre 0 y 25.
// Retorno: true si el grupo esta presente.
bool Board::hasGateGroup(int groupIndex) const {
    if (groupIndex < 0 || groupIndex >= 26) {
        return false;
    }
    return gateGroups[groupIndex];
}

// Consulta si existe un grupo de interruptores.
// groupIndex: letra del grupo entre 0 y 25.
// Retorno: true si el grupo esta presente.
bool Board::hasSwitchGroup(int groupIndex) const {
    if (groupIndex < 0 || groupIndex >= 26) {
        return false;
    }
    return switchGroups[groupIndex];
}

// Cuenta las letras de compuerta distintas.
// Retorno: Numero de grupos.
int Board::getGateGroupCount() const {
    return gateGroupCount;
}

// Cuenta las celdas de compuerta.
// Retorno: Numero de celdas, incluidas letras repetidas.
int Board::getGateCellCount() const {
    return gateCellCount;
}

// Cuenta las celdas de interruptor.
// Retorno: Numero de celdas de interruptor.
int Board::getSwitchCellCount() const {
    return switchCellCount;
}

// Consulta el limite de seguridad temporal.
// Retorno: Segundos permitidos para solve.
int Board::getSafetyTimeSeconds() const {
    return safetyTimeSeconds;
}

// Consulta la capacidad maxima del repositorio.
// Retorno: Cantidad maxima de objetos State.
int Board::getPoolLimit() const {
    return poolLimit;
}

// Consulta la heuristica inicial del archivo.
// Retorno: ZERO, ORDEN, RAY o CUSTOM.
std::string Board::getHeuristicName() const {
    return heuristicName;
}

// Consulta la politica inicial del archivo.
// Retorno: LEVEL, DEPTH o COST.
std::string Board::getOrderPolicyName() const {
    return orderPolicyName;
}