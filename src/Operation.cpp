#include "Operation.h"

// Asocia un robot a una direccion y sus incrementos de fila y columna.
// symbol: simbolo del robot.
// moveDirection: direccion fija.
// changeInRow: incremento de fila.
// changeInColumn: incremento de columna.
// Retorno: Sin valor de retorno.
Operation::Operation(char symbol, char moveDirection,
                     int changeInRow, int changeInColumn)
    : robotSymbol(symbol),
      direction(moveDirection),
      rowDelta(changeInRow),
      colDelta(changeInColumn) {
}

// Permite destruir las operaciones derivadas mediante un puntero a la clase base.
// Retorno: Sin valor de retorno.
Operation::~Operation() {
}

// Consulta el robot de esta operacion.
// Retorno: Simbolo @ o digito auxiliar.
char Operation::getRobotSymbol() const {
    return robotSymbol;
}

// Consulta la direccion fija de esta operacion.
// Retorno: U, D, L o R.
char Operation::getDirection() const {
    return direction;
}

// Aplica obstaculos, momento, friccion e interruptores y enlaza el sucesor con current.
// current: estado de origen que debe seguir intacto.
// next: buffer distinto donde escribir el sucesor.
// Retorno: true si avanzo al menos una celda; false si los datos o el movimiento son invalidos.
bool Operation::slide(State* current, State* next) const {
    if (current == nullptr || next == nullptr || current == next) {
        return false;
    }

    const Board* board = current->getBoard();
    if (board == nullptr ||
        current->getRobotCount() != board->getRobotCount() ||
        current->getG() < 0 || current->getG() == INT_MAX) {
        return false;
    }

    int robotIndex = board->getRobotIndex(robotSymbol);
    if (robotIndex < 0) {
        return false;
    }

    int position = current->getPosition(robotIndex);
    if (position < 0 || position >= board->getCellCount()) {
        return false;
    }

    int width = board->getWidth();
    int height = board->getHeight();
    int row = position / width;
    int col = position % width;
    int momentum = board->getInitialMomentum();
    int friction = board->getFriction(robotIndex);
    if (momentum <= 0 || friction < 0) {
        return false;
    }

    int distance = 0;
    while (true) {
        int nextRow = row + rowDelta;
        int nextCol = col + colDelta;

        if (nextRow < 0 || nextRow >= height ||
            nextCol < 0 || nextCol >= width) {
            break;
        }

        int candidate = nextRow * width + nextCol;
        char terrain = board->getTerrain(candidate);
        if (terrain == '#') {
            break;
        }
        if (terrain >= 'A' && terrain <= 'Z' &&
            !current->isGateOpen(terrain - 'A')) {
            break;
        }

        bool occupied = false;
        for (int i = 0; i < current->getRobotCount(); ++i) {
            if (i != robotIndex &&
                current->getPosition(i) == candidate) {
                occupied = true;
                break;
            }
        }
        if (occupied) {
            break;
        }

        row = nextRow;
        col = nextCol;
        ++distance;

        if (friction > 0) {
            momentum -= friction;
            if (momentum <= 0) {
                break;
            }
        }
    }

    if (distance == 0) {
        return false;
    }

    int destination = row * width + col;
    next->reset(board, current->getRobotCount());
    next->copyConfigurationFrom(current);
    next->setPosition(robotIndex, destination);

    char landing = board->getTerrain(destination);
    if (landing >= 'a' && landing <= 'z') {
        next->activateSwitch(landing - 'a');
    }

    next->setScores(current->getG() + 1, 0, 0);
    next->setParent(current);
    next->setOperation(robotSymbol, direction);
    return true;
}