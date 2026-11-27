#include "Solver.h"

// Compara lexicograficamente (f,g,h,q,id), manteniendo f como primera clave.
// first: primer estado prestado.
// second: segundo estado prestado.
// Retorno: true si first tiene prioridad sobre second.
bool Solver::lessLevel(const State* first, const State* second) {
    if (first->getF() != second->getF()) {
        return first->getF() < second->getF();
    }
    if (first->getG() != second->getG()) {
        return first->getG() < second->getG();
    }
    if (first->getH() != second->getH()) {
        return first->getH() < second->getH();
    }
    if (first->getQ() != second->getQ()) {
        return first->getQ() < second->getQ();
    }
    return first->getGenerationOrder() <
           second->getGenerationOrder();
}

// Compara (f,g descendente,h,q,id) sin negar enteros sin signo.
// first: primer estado prestado.
// second: segundo estado prestado.
// Retorno: true si first tiene prioridad sobre second.
bool Solver::lessDepth(const State* first, const State* second) {
    if (first->getF() != second->getF()) {
        return first->getF() < second->getF();
    }
    if (first->getG() != second->getG()) {
        return first->getG() > second->getG();
    }
    if (first->getH() != second->getH()) {
        return first->getH() < second->getH();
    }
    if (first->getQ() != second->getQ()) {
        return first->getQ() < second->getQ();
    }
    return first->getGenerationOrder() <
           second->getGenerationOrder();
}

// Compara (f,q,h,g descendente,id), siempre con f primero.
// first: primer estado prestado.
// second: segundo estado prestado.
// Retorno: true si first tiene prioridad sobre second.
bool Solver::lessCost(const State* first, const State* second) {
    if (first->getF() != second->getF()) {
        return first->getF() < second->getF();
    }
    if (first->getQ() != second->getQ()) {
        return first->getQ() < second->getQ();
    }
    if (first->getH() != second->getH()) {
        return first->getH() < second->getH();
    }
    if (first->getG() != second->getG()) {
        return first->getG() > second->getG();
    }
    return first->getGenerationOrder() <
           second->getGenerationOrder();
}

// Construye exactamente 4R operaciones U,D,L,R y la heuristica del tablero prestado.
// sourceBoard: tablero prestado e inmutable.
// Retorno: Sin valor de retorno; isReady y getStatus informan fallos.
Solver::Solver(Board* sourceBoard)
    : board(sourceBoard),
      pool(nullptr),
      open(nullptr),
      all(nullptr),
      operations(nullptr),
      operationCount(0),
      heuristic(nullptr),
      heuristicName(),
      policyName(),
      status(NOT_RUN),
      generatedCount(0),
      expandedCount(0),
      solutionCost(-1),
      elapsedSeconds(0.0),
      ready(false) {
    if (board == nullptr) {
        status = ERROR_CONFIG;
        return;
    }

    heuristicName = board->getHeuristicName();
    policyName = board->getOrderPolicyName();
    const int robotCount = board->getRobotCount();
    if (robotCount < 1 || robotCount > 10) {
        status = ERROR_CONFIG;
        return;
    }

    operationCount = 4 * robotCount;
    operations = new (std::nothrow) Operation*[operationCount];
    if (operations == nullptr) {
        status = MEMORY_LIMIT;
        return;
    }

    for (int i = 0; i < operationCount; ++i) {
        operations[i] = nullptr;
    }

    for (int robot = 0; robot < robotCount; ++robot) {
        char symbol = board->getRobotSymbol(robot);
        int base = 4 * robot;

        operations[base] = new (std::nothrow) Up(symbol);
        operations[base + 1] = new (std::nothrow) Down(symbol);
        operations[base + 2] = new (std::nothrow) Left(symbol);
        operations[base + 3] = new (std::nothrow) Right(symbol);

        for (int direction = 0; direction < 4; ++direction) {
            if (operations[base + direction] == nullptr) {
                status = MEMORY_LIMIT;
                return;
            }
        }
    }

    heuristic = new (std::nothrow) Heuristic(board);
    if (heuristic == nullptr) {
        status = MEMORY_LIMIT;
        return;
    }
    if (!heuristic->isReady()) {
        status = ERROR_CONFIG;
        return;
    }

    ready = true;
}

// Desasocia el pool y destruye primero los indices y despues los estados propietarios.
// Retorno: Ninguno.
void Solver::clearSearch() {
    if (pool != nullptr) {
        pool->attach(nullptr, nullptr);
    }

    delete open;
    open = nullptr;

    delete all;
    all = nullptr;

    delete pool;
    pool = nullptr;
}

// Libera busqueda, operaciones polimorficas y heuristica; no destruye Board.
// Retorno: Sin valor de retorno.
Solver::~Solver() {
    clearSearch();

    if (operations != nullptr) {
        for (int i = 0; i < operationCount; ++i) {
            delete operations[i];
        }
    }
    delete[] operations;
    delete heuristic;
}

// Consulta si el tablero y los componentes de busqueda estan preparados.
// Retorno: true si se puede resolver.
bool Solver::isReady() const {
    return ready;
}

// Valida ambos nombres y selecciona heuristica y politica mediante tablas.
// selectedHeuristic: nombre de heuristica solicitado.
// selectedPolicy: nombre de politica solicitado.
// Retorno: true si la seleccion completa es valida.
bool Solver::configure(const char* selectedHeuristic,
                       const char* selectedPolicy) {
    if (!ready || heuristic == nullptr ||
        selectedHeuristic == nullptr || selectedPolicy == nullptr) {
        return false;
    }

    const char* policies[3] = {"LEVEL", "DEPTH", "COST"};
    bool validPolicy = false;

    for (int i = 0; i < 3; ++i) {
        if (std::strcmp(selectedPolicy, policies[i]) == 0) {
            validPolicy = true;
            break;
        }
    }

    if (!validPolicy ||
        !heuristic->selectMode(selectedHeuristic)) {
        return false;
    }

    heuristicName = selectedHeuristic;
    policyName = selectedPolicy;
    return true;
}

// Consulta el resultado de la ultima busqueda.
// Retorno: Estado SOLVED, NO_SOLUTION, TIME_LIMIT, MEMORY_LIMIT u otro diagnostico.
Solver::Status Solver::getStatus() const {
    return status;
}

// Consulta cuantos estados distintos fueron admitidos durante solve.
// Retorno: Conteo acumulado; incluye el inicio y regeneraciones posteriores a podas.
unsigned long long Solver::getGeneratedCount() const {
    return generatedCount;
}

// Consulta cuantos estados se expandieron durante solve.
// Retorno: Conteo acumulado; puede incluir padres reabiertos.
unsigned long long Solver::getExpandedCount() const {
    return expandedCount;
}

// Consulta la longitud de la ultima solucion.
// Retorno: Movimientos, o -1 si no hay una solucion.
int Solver::getSolutionCost() const {
    return solutionCost;
}

// Consulta el tiempo medido de la ultima llamada a solve.
// Retorno: Segundos de busqueda; excluye carga del archivo y precalculo del constructor.
double Solver::getElapsedSeconds() const {
    return elapsedSeconds;
}

// Mide tiempo monotono desde el instante inicial.
// began: instante monotono de inicio.
// Retorno: Segundos transcurridos como double.
static double secondsSince(
    const std::chrono::steady_clock::time_point* began) {
    return std::chrono::duration<double>(
        std::chrono::steady_clock::now() - *began).count();
}

// Ejecuta A* con deteccion de repetidos, limites y reservas que protegen current durante cada poda.
// Retorno: Cadena de movimientos si resuelve; vacia en otro caso, cuyo motivo queda en status.
std::string Solver::solve() {
    clearSearch();
    generatedCount = 0;
    expandedCount = 0;
    solutionCost = -1;
    elapsedSeconds = 0.0;

    if (!ready) {
        return std::string();
    }

    status = NOT_RUN;
    const std::chrono::steady_clock::time_point began =
        std::chrono::steady_clock::now();

    const char* policies[3] = {"LEVEL", "DEPTH", "COST"};
    StateLess comparators[3] = {
        &Solver::lessLevel,
        &Solver::lessDepth,
        &Solver::lessCost
    };
    StateLess selectedComparator = nullptr;

    for (int i = 0; i < 3; ++i) {
        if (policyName == policies[i]) {
            selectedComparator = comparators[i];
            break;
        }
    }

    if (selectedComparator == nullptr) {
        status = ERROR_CONFIG;
        elapsedSeconds = secondsSince(&began);
        return std::string();
    }

    pool = new (std::nothrow) Pool(board->getPoolLimit());
    if (pool == nullptr || !pool->isReady()) {
        status = MEMORY_LIMIT;
        elapsedSeconds = secondsSince(&began);
        return std::string();
    }

    open = new (std::nothrow) Heap(pool, selectedComparator);
    all = new (std::nothrow) HashTable(pool);
    if (open == nullptr || all == nullptr) {
        status = MEMORY_LIMIT;
        elapsedSeconds = secondsSince(&began);
        return std::string();
    }
    pool->attach(open, all);

    State* start = pool->create();
    if (start == nullptr) {
        status = MEMORY_LIMIT;
        elapsedSeconds = secondsSince(&began);
        return std::string();
    }

    start->reset(board, board->getRobotCount());
    for (int robot = 0; robot < board->getRobotCount(); ++robot) {
        start->setPosition(
            robot, board->getInitialPosition(robot));
    }
    start->setGenerationOrder(0);

    const bool startUnreachable = !heuristic->isStartReachable();
    unsigned long long initialH = 0;
    int initialQ = heuristic->tieBreak(start);
    if ((!startUnreachable && !heuristic->estimate(start, &initialH)) ||
        initialQ < 0) {
        status = ERROR_CONFIG;
        elapsedSeconds = secondsSince(&began);
        return std::string();
    }
    start->setScores(0, initialH, initialQ);

    if (!all->insert(start)) {
        status = MEMORY_LIMIT;
        elapsedSeconds = secondsSince(&began);
        return std::string();
    }
    if (!open->push(start)) {
        all->erase(start);
        pool->release(start);
        status = MEMORY_LIMIT;
        elapsedSeconds = secondsSince(&began);
        return std::string();
    }

    generatedCount = 1;
    while (!open->isEmpty()) {
        if (secondsSince(&began) >= board->getSafetyTimeSeconds()) {
            status = TIME_LIMIT;
            elapsedSeconds = secondsSince(&began);
            return std::string();
        }

        State* current = open->pop();
        if (current->isGoal()) {
            std::string result = current->getOperations();
            solutionCost = current->getG();
            status = SOLVED;
            elapsedSeconds = secondsSince(&began);
            return result;
        }

        // Si ni el grafo relajado conecta el inicio con la meta, ningún
        // sucesor real puede alcanzarla. La frontera se agota aquí.
        if (startUnreachable) {
            continue;
        }

        ++expandedCount;
        for (int i = 0; i < operationCount; ++i) {
            if (secondsSince(&began) >= board->getSafetyTimeSeconds()) {
                status = TIME_LIMIT;
                elapsedSeconds = secondsSince(&began);
                return std::string();
            }

            // Una poda puede reabrir current, pero no debe reciclarlo
            // mientras se siguen generando sus operaciones.
            State* next = pool->create(current);
            if (next == nullptr) {
                status = MEMORY_LIMIT;
                elapsedSeconds = secondsSince(&began);
                return std::string();
            }

            if (!operations[i]->apply(current, next)) {
                pool->release(next);
                continue;
            }
            if (all->contains(next)) {
                pool->release(next);
                continue;
            }

            next->setGenerationOrder(generatedCount);
            unsigned long long h = 0;
            const int q = heuristic->tieBreak(next);
            if (!heuristic->estimate(next, &h) || q < 0) {
                pool->release(next);
                status = ERROR_CONFIG;
                elapsedSeconds = secondsSince(&began);
                return std::string();
            }
            next->setScores(next->getG(), h, q);

            if (!all->insert(next)) {
                pool->release(next);
                status = MEMORY_LIMIT;
                elapsedSeconds = secondsSince(&began);
                return std::string();
            }
            if (!open->push(next)) {
                all->erase(next);
                pool->release(next);
                status = MEMORY_LIMIT;
                elapsedSeconds = secondsSince(&began);
                return std::string();
            }
            ++generatedCount;
        }
    }

    status = NO_SOLUTION;
    elapsedSeconds = secondsSince(&began);
    return std::string();
}
