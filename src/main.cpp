#include "Board.h"
#include "ConfigParser.h"
#include "Simulator.h"
#include "Solver.h"

#include <iomanip>
#include <iostream>
#include <new>
#include <string>

// Traduce el enum de resultado mediante un arreglo de nombres.
// status: enum de resultado.
// Retorno: Cadena constante de diagnostico.
static const char* statusName(Solver::Status status) {
    const char* names[6] = {
        "NOT_RUN", "SOLVED", "NO_SOLUTION",
        "TIME_LIMIT", "MEMORY_LIMIT", "ERROR_CONFIG"
    };
    int index = static_cast<int>(status);
    return (index >= 0 && index < 6) ? names[index] : "UNKNOWN";
}

// Imprime las acciones disponibles en el menu repetitivo.
// Retorno: Ninguno.
static void printMenu() {
    std::cout << "\n=== RICOCHET ROBOTS ===\n"
              << "1. Cargar y validar archivo\n"
              << "2. Mostrar tablero y parametros\n"
              << "3. Elegir heuristica y politica\n"
              << "4. Resolver\n"
              << "5. Simular ultima solucion\n"
              << "6. Simular cadena ingresada\n"
              << "0. Salir\n"
              << "Opcion: ";
}

// Muestra terreno, robots, parametros y conteos de la instancia cargada.
// board: tablero de la instancia.
// heuristicName: nombre de la heuristica activa.
// policyName: nombre de la politica activa.
// Retorno: Ninguno.
static void showBoard(const Board* board,
                      const std::string* heuristicName,
                      const std::string* policyName) {
    const int width = board->getWidth();
    const int height = board->getHeight();
    int wallCount = 0;

    std::cout << "NAME=" << board->getName() << '\n'
              << "TERRAIN\n";
    for (int row = 0; row < height; ++row) {
        for (int col = 0; col < width; ++col) {
            char cell = board->getTerrain(row * width + col);
            std::cout << cell;
            if (cell == '#') {
                ++wallCount;
            }
        }
        std::cout << '\n';
    }

    std::cout << "ROBOTS\n";
    for (int i = 0; i < board->getRobotCount(); ++i) {
        int position = board->getInitialPosition(i);
        std::cout << board->getRobotSymbol(i) << "=("
                  << position / width << ',' << position % width
                  << ") FRICTION=" << board->getFriction(i) << '\n';
    }

    std::cout << "WIDTH=" << width << " HEIGHT=" << height << '\n'
              << "GOAL=(" << board->getGoalPosition() / width << ','
              << board->getGoalPosition() % width << ")\n"
              << "INITIAL_MOMENTUM=" << board->getInitialMomentum() << '\n'
              << "HEURISTIC=" << *heuristicName << '\n'
              << "ORDER_POLICY=" << *policyName << '\n'
              << "SAFETY_TIME_SECONDS="
              << board->getSafetyTimeSeconds() << '\n'
              << "POOL_LIMIT=" << board->getPoolLimit() << '\n'
              << "CELLS=" << board->getCellCount() << '\n'
              << "WALLS=" << wallCount << '\n'
              << "ROBOTS=" << board->getRobotCount() << '\n'
              << "GATE_GROUPS=" << board->getGateGroupCount() << '\n'
              << "GATE_CELLS=" << board->getGateCellCount() << '\n'
              << "SWITCH_CELLS=" << board->getSwitchCellCount() << '\n';
}

// Entrega la cadena sin conversion al simulador y muestra su diagnostico.
// simulator: simulador preparado para el tablero cargado.
// sequence: cadena de operaciones prestada.
// Retorno: Ninguno.
static void runSimulation(Simulator* simulator,
                          const std::string* sequence) {
    if (!simulator->simulate(sequence, &std::cout)) {
        std::cout << "SIMULATION_ERROR=" << simulator->getError()
                  << " POSITION=" << simulator->getErrorPosition() << '\n';
    }
}

// Gestiona el menu, la sustitucion segura de la partida y la liberacion al salir.
// Retorno: Cero al finalizar normalmente.
int main() {
    ConfigParser parser;
    Board* board = nullptr;
    Solver* solver = nullptr;
    Simulator* simulator = nullptr;
    std::string selectedHeuristic;
    std::string selectedPolicy;
    std::string lastSequence;
    bool hasLastSolve = false;
    std::string choice;

    while (true) {
        printMenu();
        if (!std::getline(std::cin, choice) || choice == "0") {
            break;
        }

        if (choice == "1") {
            std::cout << "Ruta del archivo: ";
            std::string path;
            if (!std::getline(std::cin, path)) {
                break;
            }
            std::string error;
            Board* candidate = parser.load(path.c_str(), &error);
            if (candidate == nullptr) {
                std::cout << "ERROR_CONFIG=" << error << '\n';
                continue;
            }

            Solver* candidateSolver = new (std::nothrow) Solver(candidate);
            Simulator* candidateSimulator =
                new (std::nothrow) Simulator(candidate);
            if (candidateSolver == nullptr || candidateSimulator == nullptr ||
                !candidateSolver->isReady() ||
                !candidateSimulator->isReady()) {
                delete candidateSimulator;
                delete candidateSolver;
                delete candidate;
                std::cout << "ERROR=No se pudieron preparar "
                          << "la busqueda y el simulador\n";
                continue;
            }

            delete simulator;
            delete solver;
            delete board;
            board = candidate;
            solver = candidateSolver;
            simulator = candidateSimulator;
            selectedHeuristic = board->getHeuristicName();
            selectedPolicy = board->getOrderPolicyName();
            lastSequence.clear();
            hasLastSolve = false;
            std::cout << "Archivo cargado y validado: "
                      << board->getName() << '\n';
        } else if (choice == "2") {
            if (board == nullptr) {
                std::cout << "Cargue un archivo primero.\n";
                continue;
            }
            showBoard(board, &selectedHeuristic, &selectedPolicy);
        } else if (choice == "3") {
            if (solver == nullptr) {
                std::cout << "Cargue un archivo primero.\n";
                continue;
            }
            std::string heuristicName;
            std::string policyName;
            std::cout << "Heuristica (ZERO, ORDEN, RAY, CUSTOM): ";
            if (!std::getline(std::cin, heuristicName)) {
                break;
            }
            std::cout << "Politica (LEVEL, DEPTH, COST): ";
            if (!std::getline(std::cin, policyName)) {
                break;
            }
            if (!solver->configure(heuristicName.c_str(),
                                   policyName.c_str())) {
                std::cout << "Seleccion invalida.\n";
                continue;
            }
            selectedHeuristic = heuristicName;
            selectedPolicy = policyName;
            std::cout << "HEURISTIC=" << selectedHeuristic << '\n'
                      << "ORDER_POLICY=" << selectedPolicy << '\n';
        } else if (choice == "4") {
            if (solver == nullptr) {
                std::cout << "Cargue un archivo primero.\n";
                continue;
            }
            lastSequence = solver->solve();
            hasLastSolve = true;
            std::cout << "RESULT=" << statusName(solver->getStatus()) << '\n'
                      << "SOLUTION=" << lastSequence << '\n'
                      << "COST=" << solver->getSolutionCost() << '\n'
                      << "TIME_SECONDS=" << std::fixed
                      << std::setprecision(6)
                      << solver->getElapsedSeconds() << '\n'
                      << "GENERATED=" << solver->getGeneratedCount() << '\n'
                      << "EXPANDED=" << solver->getExpandedCount() << '\n';
        } else if (choice == "5") {
            if (simulator == nullptr || !hasLastSolve) {
                std::cout << "Ejecute solve primero.\n";
                continue;
            }
            runSimulation(simulator, &lastSequence);
        } else if (choice == "6") {
            if (simulator == nullptr) {
                std::cout << "Cargue un archivo primero.\n";
                continue;
            }
            std::cout << "Cadena de operaciones: ";
            std::string sequence;
            if (!std::getline(std::cin, sequence)) {
                break;
            }
            runSimulation(simulator, &sequence);
        } else {
            std::cout << "Opcion invalida.\n";
        }
    }

    delete simulator;
    delete solver;
    delete board;
    return 0;
}
