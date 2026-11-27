#include "State.h"

// Inicializa un espacio de estado sin asociarlo a una partida.
// Retorno: Sin valor de retorno.
State::State()
    : board(nullptr),
      robotCount(0),
      openGates(0),
      pendingSwitches(0),
      poolSlot(-1),
      heapIndex(-1),
      g(0),
      h(0),
      f(0),
      q(0),
      generationOrder(0),
      parent(nullptr),
      operation() {
    for (int i = 0; i < maxRobots; ++i) {
        positions[i] = -1;
    }
}

// Reinicia configuracion y datos de busqueda, conservando la identidad del espacio del pool.
// newBoard: tablero prestado o nullptr al liberar.
// newRobotCount: cantidad de posiciones activas.
// Retorno: Ninguno.
void State::reset(const Board* newBoard, int newRobotCount) {
    board = newBoard;
    heapIndex = -1;
    robotCount = 0;
    if (newRobotCount >= 0 && newRobotCount <= maxRobots) {
        robotCount = newRobotCount;
    }

    for (int i = 0; i < maxRobots; ++i) {
        positions[i] = -1;
    }

    openGates = 0;
    pendingSwitches = 0;
    g = 0;
    h = 0;
    f = 0;
    q = 0;
    generationOrder = 0;
    parent = nullptr;
    operation.clear();
}

// Copia solo posiciones y mascaras; no copia scores, padre ni indices de estructuras.
// other: estado origen o configuracion a comparar.
// Retorno: Ninguno; un origen nulo no modifica el objeto.
void State::copyConfigurationFrom(const State* other) {
    if (other == nullptr) {
        return;
    }

    board = other->board;
    robotCount = other->robotCount;
    for (int i = 0; i < maxRobots; ++i) {
        positions[i] = other->positions[i];
    }
    openGates = other->openGates;
    pendingSwitches = other->pendingSwitches;
}

// Consulta el tablero compartido por este estado.
// Retorno: Puntero prestado al Board.
const Board* State::getBoard() const {
    return board;
}

// Consulta el numero de posiciones activas.
// Retorno: Cantidad de robots del estado.
int State::getRobotCount() const {
    return robotCount;
}

// Consulta una posicion actual.
// robotIndex: indice interno del robot, con @ en cero.
// Retorno: Indice lineal de celda, o -1 si el robot no existe.
int State::getPosition(int robotIndex) const {
    if (robotIndex < 0 || robotIndex >= robotCount) {
        return -1;
    }
    return positions[robotIndex];
}

// Actualiza la posicion de un robot con indice valido.
// robotIndex: indice interno del robot, con @ en cero.
// cellIndex: indice lineal de celda.
// Retorno: Ninguno.
void State::setPosition(int robotIndex, int cellIndex) {
    if (robotIndex < 0 || robotIndex >= robotCount) {
        return;
    }
    positions[robotIndex] = cellIndex;
}

// Lee el bit de apertura de una letra.
// gateIndex: letra del grupo entre 0 y 25.
// Retorno: true si la compuerta esta abierta; false para un grupo invalido.
bool State::isGateOpen(int gateIndex) const {
    if (gateIndex < 0 || gateIndex >= 26) {
        return false;
    }
    const std::uint32_t bit = std::uint32_t(1) << gateIndex;
    return (openGates & bit) != 0;
}

// Consulta si falta una activacion para alternar un grupo.
// gateIndex: letra del grupo entre 0 y 25.
// Retorno: true si la letra tiene una activacion pendiente.
bool State::hasPendingSwitch(int gateIndex) const {
    if (gateIndex < 0 || gateIndex >= 26) {
        return false;
    }
    const std::uint32_t bit = std::uint32_t(1) << gateIndex;
    return (pendingSwitches & bit) != 0;
}

// Registra una detencion: la segunda activacion limpia el pendiente y alterna la compuerta.
// gateIndex: letra del grupo entre 0 y 25.
// Retorno: Ninguno; ignora indices de grupo invalidos.
void State::activateSwitch(int gateIndex) {
    if (gateIndex < 0 || gateIndex >= 26) {
        return;
    }

    const std::uint32_t bit = std::uint32_t(1) << gateIndex;
    if ((pendingSwitches & bit) == 0) {
        pendingSwitches |= bit;
    } else {
        pendingSwitches &= ~bit;
        openGates ^= bit;
    }
}

// Consulta el costo acumulado.
// Retorno: Cantidad de movimientos desde el inicio.
int State::getG() const {
    return g;
}

// Consulta la estimacion seleccionada.
// Retorno: Valor heuristico sin signo de 64 bits.
unsigned long long State::getH() const {
    return h;
}

// Consulta la prioridad principal.
// Retorno: g+h, saturado si la suma excede el rango.
unsigned long long State::getF() const {
    return f;
}

// Consulta el desempate secundario.
// Retorno: Distancia Manhattan calculada para este estado.
int State::getQ() const {
    return q;
}

// Asigna g, h y q y calcula f evitando desbordamiento de la suma.
// newG: costo acumulado.
// newH: estimacion restante.
// newQ: desempate secundario.
// Retorno: Ninguno.
void State::setScores(int newG, unsigned long long newH,
                      int newQ) {
    g = newG;
    h = newH;
    q = newQ;

    const unsigned long long cost =
        static_cast<unsigned long long>(newG);
    if (newH > ULLONG_MAX - cost) {
        f = ULLONG_MAX;
    } else {
        f = cost + newH;
    }
}

// Consulta el orden de generacion.
// Retorno: Identificador de 64 bits.
unsigned long long State::getGenerationOrder() const {
    return generationOrder;
}

// Registra el identificador usado por ORDEN y por los desempates.
// newOrder: identificador de generacion.
// Retorno: Ninguno.
void State::setGenerationOrder(unsigned long long newOrder) {
    generationOrder = newOrder;
}

// Consulta el predecesor del camino conservado.
// Retorno: Puntero prestado al padre, o nullptr en la raiz.
State* State::getParent() const {
    return parent;
}

// Enlaza un predecesor sin tomar propiedad de el.
// newParent: predecesor prestado o nullptr.
// Retorno: Ninguno.
void State::setParent(State* newParent) {
    parent = newParent;
}

// Consulta el movimiento que genero este nodo.
// Retorno: Cadena de dos caracteres, vacia en la raiz.
std::string State::getOperation() const {
    return operation;
}

// Codifica el robot y la direccion de llegada.
// robotSymbol: simbolo que identifica al robot.
// direction: direccion U,D,L,R.
// Retorno: Ninguno.
void State::setOperation(char robotSymbol, char direction) {
    operation.clear();
    operation += robotSymbol;
    operation += direction;
}

// Comprueba que el robot principal termine sobre la meta.
// Retorno: true solo si la posicion de @ coincide con *.
bool State::isGoal() const {
    return board != nullptr &&
           robotCount > 0 &&
           positions[0] == board->getGoalPosition();
}

// Compara robots y mascaras; excluye costos, padre e identificador.
// other: estado origen o configuracion a comparar.
// Retorno: true si ambas configuraciones del juego son iguales.
bool State::sameConfiguration(const State* other) const {
    if (other == nullptr ||
        robotCount != other->robotCount ||
        openGates != other->openGates ||
        pendingSwitches != other->pendingSwitches) {
        return false;
    }

    for (int i = 0; i < robotCount; ++i) {
        if (positions[i] != other->positions[i]) {
            return false;
        }
    }
    return true;
}

// Combina posiciones y mascaras mediante mezcla multiplicativa de 64 bits.
// Retorno: Hash de configuracion; la igualdad completa debe comprobarse aparte.
unsigned long long State::configurationHash() const {
    const unsigned long long prime = 1099511628211ULL;
    unsigned long long hash = 1469598103934665603ULL;

    hash ^= static_cast<unsigned long long>(robotCount);
    hash *= prime;

    for (int i = 0; i < robotCount; ++i) {
        hash ^= static_cast<unsigned long long>(
            static_cast<unsigned int>(positions[i]));
        hash *= prime;
    }

    hash ^= static_cast<unsigned long long>(openGates);
    hash *= prime;
    hash ^= static_cast<unsigned long long>(pendingSwitches);
    hash *= prime;
    return hash;
}

// Recorre la cadena de padres y escribe los movimientos en orden desde la raiz.
// Retorno: Secuencia compatible con Simulator; vacia si no hay movimientos o una operacion es invalida.
std::string State::getOperations() const {
    const State* node = this;
    std::string::size_type moveCount = 0;
    while (node->parent != nullptr) {
        ++moveCount;
        node = node->parent;
    }

    if (moveCount == 0) {
        return std::string();
    }

    std::string result(moveCount * 3 - 1, ' ');
    node = this;
    for (std::string::size_type remaining = moveCount;
         remaining > 0; --remaining) {
        if (node->operation.size() != 2) {
            return std::string();
        }

        const std::string::size_type index = (remaining - 1) * 3;
        result[index] = node->operation[0];
        result[index + 1] = node->operation[1];
        node = node->parent;
    }
    return result;
}
