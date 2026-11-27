#include "Heuristic.h"

// Selecciona el modo inicial y precalcula las distancias desde la meta.
// sourceBoard: tablero prestado e inmutable.
// Retorno: Sin valor de retorno; consultar isReady.
Heuristic::Heuristic(const Board* sourceBoard)
    : board(sourceBoard),
      rayDistances(nullptr),
      supportDistances(nullptr),
      workQueue(nullptr),
      workDistances(nullptr),
      visited(nullptr),
      visitSerial(0),
      cellCount(0),
      selectedMethod(nullptr),
      customReady(false),
      ready(false) {
    if (board == nullptr) {
        return;
    }

    cellCount = board->getCellCount();
    if (cellCount <= 0) {
        return;
    }

    const std::string initialMode = board->getHeuristicName();
    if (!selectMode(initialMode.c_str())) {
        return;
    }

    rayDistances = new (std::nothrow) int[cellCount];
    if (rayDistances == nullptr) {
        return;
    }

    ready = buildRayDistances();
}

// Libera las distancias precalculadas sin destruir el tablero prestado.
// Retorno: Sin valor de retorno.
Heuristic::~Heuristic() {
    delete[] rayDistances;
    clearCustom();
}

// Consulta si seleccion y precalculo terminaron correctamente.
// Retorno: true si estimate puede utilizarse.
bool Heuristic::isReady() const {
    return ready;
}

// Comprueba conectividad del inicio en el grafo relajado.
// Retorno: false demuestra que no existe un camino real a la meta.
bool Heuristic::isStartReachable() const {
    if (!ready) {
        return false;
    }

    int start = board->getInitialPosition(0);
    return getRayDistance(start) >= 0;
}

// Consulta el nivel BFS de una celda en el grafo de rayos.
// cellIndex: indice lineal de celda.
// Retorno: Distancia, o -1 para una celda invalida o desconectada.
int Heuristic::getRayDistance(int cellIndex) const {
    if (rayDistances == nullptr ||
        cellIndex < 0 || cellIndex >= cellCount) {
        return -1;
    }

    return rayDistances[cellIndex];
}

// Ejecuta BFS desde la meta por filas y columnas; solo # bloquea los rayos.
// Retorno: true si las distancias pudieron construirse.
bool Heuristic::buildRayDistances() {
    if (rayDistances == nullptr || board == nullptr) {
        return false;
    }

    for (int i = 0; i < cellCount; ++i) {
        rayDistances[i] = -1;
    }

    int goal = board->getGoalPosition();
    int width = board->getWidth();
    int height = board->getHeight();

    if (goal < 0 || goal >= cellCount ||
        width <= 0 || height <= 0) {
        return false;
    }

    int* queue = new (std::nothrow) int[cellCount];
    if (queue == nullptr) {
        return false;
    }

    const int rowDelta[4] = {-1, 1, 0, 0};
    const int colDelta[4] = {0, 0, -1, 1};

    int head = 0;
    int tail = 0;
    rayDistances[goal] = 0;
    queue[tail++] = goal;

    while (head < tail) {
        int current = queue[head++];
        int currentRow = current / width;
        int currentCol = current % width;

        for (int direction = 0; direction < 4; ++direction) {
            int row = currentRow + rowDelta[direction];
            int col = currentCol + colDelta[direction];

            while (row >= 0 && row < height &&
                   col >= 0 && col < width) {
                int cell = row * width + col;
                if (board->getTerrain(cell) == '#') {
                    break;
                }

                if (rayDistances[cell] == -1) {
                    rayDistances[cell] = rayDistances[current] + 1;
                    queue[tail++] = cell;
                }

                row += rowDelta[direction];
                col += colDelta[direction];
            }
        }
    }

    delete[] queue;
    return true;
}

// Asigna h=0 como linea base no informada.
// state: estado prestado que se consulta o modifica.
// value: salida de la estimacion, escrita por puntero.
// Retorno: true; escribe cero en value.
bool Heuristic::estimateZero(const State* state,
                             unsigned long long* value) const {
    (void)state;
    *value = 0;
    return true;
}

// Utiliza el identificador completo de generacion como h.
// state: estado prestado que se consulta o modifica.
// value: salida de la estimacion, escrita por puntero.
// Retorno: true; escribe el id en value.
bool Heuristic::estimateOrder(const State* state,
                              unsigned long long* value) const {
    *value = state->getGenerationOrder();
    return true;
}

// Estima con el nivel de la posicion de @ en el grafo relajado.
// state: estado prestado que se consulta o modifica.
// value: salida de la estimacion, escrita por puntero.
// Retorno: true y valor escrito; false si la celda no tiene nivel.
bool Heuristic::estimateRay(const State* state,
                            unsigned long long* value) const {
    int distance = getRayDistance(state->getPosition(0));
    if (distance < 0) {
        return false;
    }
    *value = static_cast<unsigned long long>(distance);
    return true;
}

// Pondera una ruta de @ con auxiliares/compuertas fijos o estima el apoyo necesario.
// state: estado prestado que se consulta o modifica.
// value: salida de la estimacion, escrita por puntero.
// Retorno: true y valor escrito; puede sobreestimar el costo restante.
bool Heuristic::estimateCustom(const State* state,
                               unsigned long long* value) const {
    if (!customReady) {
        return false;
    }
    const unsigned long long weight = 64;
    const int route = targetRouteDistance(state);
    if (route >= 0) {
        *value = weight * static_cast<unsigned long long>(route);
        return true;
    }

    int support = INT_MAX;
    for (int robot = 1; robot < board->getRobotCount(); ++robot) {
        const std::size_t offset =
            static_cast<std::size_t>(robot) * cellCount;
        const int distance = supportDistances[offset + state->getPosition(robot)];
        if (distance >= 0 && distance < support) {
            support = distance;
        }
    }

    const int ray = getRayDistance(state->getPosition(0));
    const int manhattan = tieBreak(state);
    if (ray < 0 || manhattan < 0) {
        return false;
    }
    if (support == INT_MAX) {
        *value = weight * (static_cast<unsigned long long>(ray) +
                          static_cast<unsigned long long>(manhattan / 2));
        return true;
    }

    const int friction = board->getFriction(0);
    const int momentum = board->getInitialMomentum();
    const int reach = friction == 0
        ? (board->getWidth() > board->getHeight()
           ? board->getWidth() : board->getHeight())
        : momentum / friction + (momentum % friction != 0);
    const int approach = manhattan / reach + (manhattan % reach != 0);
    // Cuatro es una penalizacion orientativa por necesitar apoyo/alineacion,
    // no una cota del costo. La ponderacion conserva f=g+h y q va despues de f.
    *value = weight * (static_cast<unsigned long long>(support) +
                      static_cast<unsigned long long>(approach) + 4);
    return true;
}

// Reserva una sola vez las tablas y buffers de CUSTOM; no crea estados de busqueda.
// Retorno: true si las reservas y el precalculo terminaron correctamente.
bool Heuristic::prepareCustom() {
    if (customReady) {
        return true;
    }
    clearCustom();
    if (board == nullptr || cellCount <= 0) {
        return false;
    }
    const std::size_t cells = static_cast<std::size_t>(cellCount);
    supportDistances = new (std::nothrow) int[cells * board->getRobotCount()];
    workQueue = new (std::nothrow) int[cells];
    workDistances = new (std::nothrow) int[cells];
    visited = new (std::nothrow) unsigned int[cells]();
    if (supportDistances == nullptr || workQueue == nullptr ||
        workDistances == nullptr || visited == nullptr ||
        !buildSupportDistances()) {
        clearCustom();
        return false;
    }
    customReady = true;
    return true;
}

// Libera las tablas de CUSTOM y deja la preparacion reintentable.
// Retorno: Ninguno; Board sigue siendo prestado.
void Heuristic::clearCustom() {
    delete[] supportDistances;
    delete[] workQueue;
    delete[] workDistances;
    delete[] visited;
    supportDistances = nullptr;
    workQueue = nullptr;
    workDistances = nullptr;
    visited = nullptr;
    visitSerial = 0;
    customReady = false;
}

// Desliza en un modelo auxiliar que mantiene fijas las compuertas y no activa interruptores.
// state: configuracion prestada; nullptr usa compuertas cerradas y omite otros robots.
// robotIndex: robot cuya friccion se utiliza.
// source: celda de partida en el grafo auxiliar.
// directionIndex: indice de U,D,L,R en los arreglos de incrementos.
// Retorno: Celda de detencion proyectada; source si no avanza.
int Heuristic::slideProjected(const State* state, int robotIndex,
                              int source, int directionIndex) const {
    const int rowDelta[4] = {-1, 1, 0, 0};
    const int colDelta[4] = {0, 0, -1, 1};
    const int width = board->getWidth();
    const int height = board->getHeight();
    const int friction = board->getFriction(robotIndex);
    const int momentum = board->getInitialMomentum();
    const int maximum = friction == 0
        ? (width > height ? width : height)
        : momentum / friction + (momentum % friction != 0);
    int row = source / width;
    int col = source % width;
    for (int step = 0; step < maximum; ++step) {
        const int nextRow = row + rowDelta[directionIndex];
        const int nextCol = col + colDelta[directionIndex];
        if (nextRow < 0 || nextRow >= height || nextCol < 0 || nextCol >= width) {
            break;
        }
        const int cell = nextRow * width + nextCol;
        const char terrain = board->getTerrain(cell);
        if (terrain == '#' || (terrain >= 'A' && terrain <= 'Z' &&
            (state == nullptr || !state->isGateOpen(terrain - 'A')))) {
            break;
        }
        bool occupied = false;
        if (state != nullptr) {
            for (int robot = 0; robot < state->getRobotCount(); ++robot) {
                if (robot != robotIndex && state->getPosition(robot) == cell) {
                    occupied = true;
                    break;
                }
            }
        }
        if (occupied) {
            break;
        }
        row = nextRow;
        col = nextCol;
    }
    return row * width + col;
}

// Busca una ruta de @ con auxiliares y apertura de compuertas congelados.
// state: configuracion prestada. Las activaciones futuras se omiten solo en esta estimacion.
// Retorno: Movimientos del modelo auxiliar, o -1 si no encuentra una ruta.
int Heuristic::targetRouteDistance(const State* state) const {
    ++visitSerial;
    if (visitSerial == 0) {
        for (int cell = 0; cell < cellCount; ++cell) {
            visited[cell] = 0;
        }
        ++visitSerial;
    }
    const int goal = board->getGoalPosition();
    const int start = state->getPosition(0);
    int head = 0;
    int tail = 0;
    visited[start] = visitSerial;
    workDistances[start] = 0;
    workQueue[tail++] = start;
    while (head < tail) {
        const int current = workQueue[head++];
        if (current == goal) {
            return workDistances[current];
        }
        for (int direction = 0; direction < 4; ++direction) {
            const int next = slideProjected(state, 0, current, direction);
            if (visited[next] == visitSerial) {
                continue;
            }
            visited[next] = visitSerial;
            workDistances[next] = workDistances[current] + 1;
            workQueue[tail++] = next;
        }
    }
    return -1;
}

// Precalcula rutas auxiliares a celdas vecinas de la meta mediante aristas invertidas.
// Retorno: true si pudo reservar los arreglos temporales y completar las BFS.
bool Heuristic::buildSupportDistances() {
    const std::size_t cells = static_cast<std::size_t>(cellCount);
    const std::size_t none = static_cast<std::size_t>(-1);
    std::size_t* first = new (std::nothrow) std::size_t[cells];
    int* sources = new (std::nothrow) int[4 * cells];
    std::size_t* nextEdge = new (std::nothrow) std::size_t[4 * cells];
    if (first == nullptr || sources == nullptr || nextEdge == nullptr) {
        delete[] first;
        delete[] sources;
        delete[] nextEdge;
        return false;
    }
    const int goal = board->getGoalPosition();
    const int width = board->getWidth();
    const int height = board->getHeight();
    const int rowDelta[4] = {-1, 1, 0, 0};
    const int colDelta[4] = {0, 0, -1, 1};
    for (int robot = 1; robot < board->getRobotCount(); ++robot) {
        int* distances = supportDistances + static_cast<std::size_t>(robot) * cells;
        for (int cell = 0; cell < cellCount; ++cell) {
            first[cell] = none;
            distances[cell] = -1;
        }
        std::size_t edges = 0;
        for (int current = 0; current < cellCount; ++current) {
            if (board->getTerrain(current) == '#') {
                continue;
            }
            for (int direction = 0; direction < 4; ++direction) {
                const int next = slideProjected(nullptr, robot, current, direction);
                if (next == current) {
                    continue;
                }
                sources[edges] = current;
                nextEdge[edges] = first[next];
                first[next] = edges++;
            }
        }
        int head = 0;
        int tail = 0;
        for (int direction = 0; direction < 4; ++direction) {
            const int row = goal / width + rowDelta[direction];
            const int col = goal % width + colDelta[direction];
            if (row < 0 || row >= height || col < 0 || col >= width) {
                continue;
            }
            const int cell = row * width + col;
            const char terrain = board->getTerrain(cell);
            if (terrain == '#' || (terrain >= 'A' && terrain <= 'Z')) {
                continue;
            }
            distances[cell] = 0;
            workQueue[tail++] = cell;
        }
        while (head < tail) {
            const int current = workQueue[head++];
            for (std::size_t edge = first[current]; edge != none; edge = nextEdge[edge]) {
                const int previous = sources[edge];
                if (distances[previous] >= 0) {
                    continue;
                }
                distances[previous] = distances[current] + 1;
                workQueue[tail++] = previous;
            }
        }
    }
    delete[] first;
    delete[] sources;
    delete[] nextEdge;
    return true;
}

// Valida el estado y despacha la funcion seleccionada por puntero a metodo.
// state: estado prestado que se consulta o modifica.
// value: salida de la estimacion, escrita por puntero.
// Retorno: true si escribe una estimacion valida en value.
bool Heuristic::estimate(const State* state,
                         unsigned long long* value) const {
    if (!ready || state == nullptr ||
        state->getBoard() != board ||
        selectedMethod == nullptr || value == nullptr) {
        return false;
    }

    return (this->*selectedMethod)(state, value);
}

// Calcula Manhattan entre @ y la meta para romper empates de f.
// state: estado prestado que se consulta o modifica.
// Retorno: Distancia no negativa, o -1 para datos invalidos.
int Heuristic::tieBreak(const State* state) const {
    if (board == nullptr || state == nullptr ||
        state->getBoard() != board) {
        return -1;
    }

    int width = board->getWidth();
    int position = state->getPosition(0);
    int goal = board->getGoalPosition();

    if (width <= 0 || position < 0 || position >= cellCount) {
        return -1;
    }

    int rowDifference = position / width - goal / width;
    int colDifference = position % width - goal % width;

    if (rowDifference < 0) {
        rowDifference = -rowDifference;
    }
    if (colDifference < 0) {
        colDifference = -colDifference;
    }

    return rowDifference + colDifference;
}

// Busca el nombre en un arreglo y selecciona su puntero a metodo.
// mode: nombre de heuristica.
// Retorno: true si reconoce ZERO, ORDEN, RAY o CUSTOM.
bool Heuristic::selectMode(const char* mode) {
    if (mode == nullptr) {
        return false;
    }
    const char* names[4] = {"ZERO", "ORDEN", "RAY", "CUSTOM"};
    EstimateMethod methods[4] = {
        &Heuristic::estimateZero,
        &Heuristic::estimateOrder,
        &Heuristic::estimateRay,
        &Heuristic::estimateCustom
    };
    PrepareMethod preparations[4] = {nullptr, nullptr, nullptr, &Heuristic::prepareCustom};

    for (int i = 0; i < 4; ++i) {
        if (std::strcmp(mode, names[i]) == 0) {
            if (preparations[i] != nullptr && !(this->*preparations[i])()) {
                return false;
            }
            selectedMethod = methods[i];
            return true;
        }
    }

    return false;
}
