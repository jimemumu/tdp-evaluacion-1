#include "Simulator.h"

// Crea operaciones y dos buffers propios de simulacion para el tablero prestado.
// sourceBoard: tablero prestado e inmutable.
// Retorno: Sin valor de retorno; consultar isReady.
Simulator::Simulator(const Board* sourceBoard)
    : board(sourceBoard),
      operations(nullptr),
      operationCount(0),
      current(nullptr),
      buffer(nullptr),
      error(),
      errorPosition(-1),
      moveCount(0),
      ready(false) {
    if (board == nullptr || board->getRobotCount() <= 0) {
        return;
    }

    operationCount = 4 * board->getRobotCount();
    operations = new (std::nothrow) Operation*[operationCount];
    if (operations == nullptr) {
        return;
    }

    for (int i = 0; i < operationCount; ++i) {
        operations[i] = nullptr;
    }

    for (int robot = 0; robot < board->getRobotCount(); ++robot) {
        char symbol = board->getRobotSymbol(robot);
        int first = 4 * robot;

        operations[first] = new (std::nothrow) Up(symbol);
        operations[first + 1] = new (std::nothrow) Down(symbol);
        operations[first + 2] = new (std::nothrow) Left(symbol);
        operations[first + 3] = new (std::nothrow) Right(symbol);

        if (operations[first] == nullptr ||
            operations[first + 1] == nullptr ||
            operations[first + 2] == nullptr ||
            operations[first + 3] == nullptr) {
            return;
        }
    }

    current = new (std::nothrow) State;
    buffer = new (std::nothrow) State;
    ready = current != nullptr && buffer != nullptr;
}

// Destruye buffers y operaciones; conserva el Board prestado.
// Retorno: Sin valor de retorno.
Simulator::~Simulator() {
    delete current;
    delete buffer;

    if (operations != nullptr) {
        for (int i = 0; i < operationCount; ++i) {
            delete operations[i];
        }
    }
    delete[] operations;
}

// Consulta si se pudieron preparar los buffers y operaciones.
// Retorno: true si se puede simular.
bool Simulator::isReady() const {
    return ready;
}

// Busca por robot y direccion en el arreglo de objetos polimorficos.
// robotSymbol: simbolo que identifica al robot.
// direction: direccion U,D,L,R.
// Retorno: Puntero prestado a la operacion, o nullptr si no existe.
Operation* Simulator::findOperation(
    char robotSymbol, char direction) const {
    for (int i = 0; i < operationCount; ++i) {
        if (operations[i]->getRobotSymbol() == robotSymbol &&
            operations[i]->getDirection() == direction) {
            return operations[i];
        }
    }
    return nullptr;
}

// Imprime una celda por caracter, robots, terreno oculto, compuertas y condicion de meta.
// output: flujo de salida prestado.
// state: estado prestado que se consulta o modifica.
// step: numero de paso.
// move: token aplicado.
// distance: celdas recorridas.
// Retorno: Ninguno; una salida nula no imprime.
void Simulator::printState(std::ostream* output, const State* state,
                           int step, const char* move,
                           int distance) const {
    if (output == nullptr || state == nullptr) {
        return;
    }

    if (step == 0) {
        *output << "STEP=0 INITIAL\n";
    } else {
        *output << "STEP=" << step
                << " MOVE=" << move
                << " DISTANCE=" << distance << '\n';
    }

    int width = board->getWidth();
    int height = board->getHeight();

    for (int row = 0; row < height; ++row) {
        for (int col = 0; col < width; ++col) {
            int cell = row * width + col;
            char visible = board->getTerrain(cell);

            for (int robot = 0; robot < board->getRobotCount(); ++robot) {
                if (state->getPosition(robot) == cell) {
                    visible = board->getRobotSymbol(robot);
                    break;
                }
            }

            *output << visible;
        }
        *output << '\n';
    }

    *output << "ROBOTS:";
    for (int robot = 0; robot < board->getRobotCount(); ++robot) {
        int position = state->getPosition(robot);
        *output << ' ' << board->getRobotSymbol(robot)
                << "=(" << position / width
                << ',' << position % width << ')';
    }
    *output << '\n';

    *output << "UNDER:";
    for (int robot = 0; robot < board->getRobotCount(); ++robot) {
        int position = state->getPosition(robot);
        *output << ' ' << board->getRobotSymbol(robot)
                << '=' << board->getTerrain(position);
    }
    *output << '\n';

    for (int group = 0; group < 26; ++group) {
        if (board->hasGateGroup(group)) {
            *output << "GATE " << static_cast<char>('A' + group)
                    << '='
                    << (state->isGateOpen(group) ? "OPEN" : "CLOSED")
                    << " PENDING="
                    << (state->hasPendingSwitch(group) ? 1 : 0)
                    << '\n';
        }
    }

    *output << "GOAL=" << (state->isGoal() ? "YES" : "NO") << '\n';
}

// Registra y opcionalmente imprime donde y por que se detuvo la simulacion.
// output: flujo de salida prestado.
// position: posicion del error en la cadena.
// cause: descripcion del fallo.
// Retorno: Ninguno.
void Simulator::setError(std::ostream* output, int position,
                         const char* cause) {
    error = cause;
    errorPosition = position;

    if (output != nullptr) {
        *output << "ERROR POSITION=" << position
                << " CAUSE=" << cause << '\n';
    }
}

// Consulta la causa del ultimo fallo de simulacion.
// Retorno: Texto del error, vacio si no hubo fallo.
std::string Simulator::getError() const {
    return error;
}

// Consulta la posicion del token que produjo el error.
// Retorno: Posicion de caracter de base uno; -1 si no hubo error.
int Simulator::getErrorPosition() const {
    return errorPosition;
}

// Consulta cuantas operaciones se aplicaron antes de terminar.
// Retorno: Cantidad de movimientos validos.
int Simulator::getMoveCount() const {
    return moveCount;
}

// Reinicia la partida, valida tokens y aplica movimientos con los mismos objetos Operation del modelo.
// sequence: cadena de operaciones prestada.
// output: flujo de salida prestado.
// Retorno: true si la cadena es valida; la salida distingue SOLVED de INCOMPLETE.
bool Simulator::simulate(const std::string* sequence, std::ostream* output) {
    error.clear();
    errorPosition = -1;
    moveCount = 0;

    if (!ready) {
        setError(output, 0, "simulador no disponible");
        return false;
    }
    if (output == nullptr) {
        setError(nullptr, 0, "salida no disponible");
        return false;
    }
    if (sequence == nullptr) {
        setError(output, 0, "cadena no disponible");
        return false;
    }

    current->reset(board, board->getRobotCount());
    buffer->reset(board, board->getRobotCount());

    for (int robot = 0; robot < board->getRobotCount(); ++robot) {
        current->setPosition(robot, board->getInitialPosition(robot));
    }

    printState(output, current, 0, "", 0);

    int index = 0;
    int length = static_cast<int>(sequence->size());

    while (index < length) {
        while (index < length &&
               std::isspace(
                   static_cast<unsigned char>((*sequence)[index]))) {
            ++index;
        }
        if (index == length) {
            break;
        }

        int start = index;
        while (index < length &&
               !std::isspace(
                   static_cast<unsigned char>((*sequence)[index]))) {
            ++index;
        }

        std::string token = sequence->substr(start, index - start);
        int position = start + 1;

        if (token.size() != 2) {
            setError(output, position, "operacion mal formada");
            return false;
        }

        int robotIndex = board->getRobotIndex(token[0]);
        if (robotIndex < 0) {
            setError(output, position, "robot inexistente");
            return false;
        }

        Operation* operation = findOperation(token[0], token[1]);
        if (operation == nullptr) {
            setError(output, position, "direccion invalida");
            return false;
        }

        int oldPosition = current->getPosition(robotIndex);
        if (!operation->apply(current, buffer)) {
            setError(output, position, "movimiento sin desplazamiento");
            return false;
        }

        int newPosition = buffer->getPosition(robotIndex);
        int width = board->getWidth();

        int rowDistance =
            oldPosition / width - newPosition / width;
        int colDistance =
            oldPosition % width - newPosition % width;

        if (rowDistance < 0) {
            rowDistance = -rowDistance;
        }
        if (colDistance < 0) {
            colDistance = -colDistance;
        }

        buffer->setParent(nullptr);

        State* previous = current;
        current = buffer;
        buffer = previous;

        ++moveCount;
        printState(output, current, moveCount, token.c_str(),
                   rowDistance + colDistance);
    }

    *output << "RESULT="
            << (current->isGoal() ? "SOLVED" : "INCOMPLETE")
            << '\n';
    return true;
}
