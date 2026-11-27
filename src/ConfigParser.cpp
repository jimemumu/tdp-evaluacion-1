#include "ConfigParser.h"

namespace {

// Lee un entero sin signo escrito en decimal y detecta desbordamientos.
// Lee decimal sin signo y comprueba el limite antes de multiplicar por diez.
// text: texto decimal de entrada.
// value: salida de la estimacion, escrita por puntero.
// Retorno: true si escribe un int no negativo en value.
bool parseNonnegativeInteger(const std::string* text, int* value) {
    if (text == nullptr || value == nullptr || text->empty()) {
        return false;
    }

    int number = 0;
    for (std::string::size_type i = 0; i < text->size(); ++i) {
        if ((*text)[i] < '0' || (*text)[i] > '9') {
            return false;
        }

        int digit = (*text)[i] - '0';
        if (number > (INT_MAX - digit) / 10) {
            return false;
        }
        number = number * 10 + digit;
    }

    *value = number;
    return true;
}

// Valida longitud, letra inicial y caracteres restantes de NAME.
// name: nombre a validar.
// Retorno: true si el nombre cumple el formato de META.
bool isValidName(const std::string* name) {
    if (name == nullptr || name->empty() || name->size() > 64) {
        return false;
    }

    char first = (*name)[0];
    if (!((first >= 'A' && first <= 'Z') ||
          (first >= 'a' && first <= 'z'))) {
        return false;
    }

    for (std::string::size_type i = 1; i < name->size(); ++i) {
        char c = (*name)[i];
        bool allowed = (c >= 'A' && c <= 'Z') ||
                       (c >= 'a' && c <= 'z') ||
                       (c >= '0' && c <= '9') ||
                       c == '_' || c == '-';
        if (!allowed) {
            return false;
        }
    }

    return true;
}

// Libera el tablero incompleto y construye un diagnostico de seccion, linea y causa.
// board: tablero de la instancia.
// error: salida opcional del diagnostico.
// section: nombre de la seccion del archivo.
// line: numero de linea.
// cause: descripcion del fallo.
// Retorno: Siempre nullptr.
Board* failParse(Board* board, std::string* error,
                 const char* section, int line, const char* cause) {
    delete board;

    if (error != nullptr) {
        std::ostringstream message;
        message << section << ", linea " << line << ": " << cause;
        *error = message.str();
    }

    return nullptr;
}
} // namespace

// Lee META, BOARD y FRICTION; valida formato, limites y consistencia antes de entregar el tablero.
// filePath: ruta del archivo.
// error: salida opcional del diagnostico.
// Retorno: Board nuevo propiedad del llamador; nullptr y mensaje contextualizado si falla.
Board* ConfigParser::load(const char* filePath, std::string* error) const {
    if (error != nullptr) {
        error->clear();
    }

    std::ifstream file(filePath == nullptr ? "" : filePath);
    if (!file) {
        return failParse(nullptr, error, "ARCHIVO", 0,
                         "no se pudo abrir el archivo");
    }

    Board* board = new Board();
    int section = 0; // 0: inicio, 1: META, 2: BOARD, 3: FRICTION
    int boardRows = 0;
    int frictionRows = 0;
    bool metaSeen[8] = {};
    int lineNumber = 0;
    std::string line;

    while (std::getline(file, line)) {
        ++lineNumber;

        if (!line.empty() && line[line.size() - 1] == '\r') {
            line.erase(line.size() - 1);
        }

        // Fuera de las filas del tablero se omiten líneas vacías
        // y comentarios que comienzan con punto y coma.
        if ((section != 2 || boardRows == board->height) &&
            (line.empty() || line[0] == ';')) {
            continue;
        }

        if (section == 0) {
            if (line != "[META]") {
                return failParse(board, error, "ARCHIVO", lineNumber,
                                 "se esperaba [META]");
            }
            section = 1;
            continue;
        }

        if (section == 1) {
            if (line == "[BOARD]") {
                const char* names[8] = {
                    "NAME", "WIDTH", "HEIGHT", "INITIAL_MOMENTUM",
                    "HEURISTIC", "ORDER_POLICY",
                    "SAFETY_TIME_SECONDS", "POOL_LIMIT"
                };

                for (int i = 0; i < 8; ++i) {
                    if (!metaSeen[i]) {
                        return failParse(board, error, "META", lineNumber,
                                         (std::string("falta la clave ") + names[i]).c_str());
                    }
                }

                if (board->width > INT_MAX / board->height) {
                    return failParse(board, error, "META", lineNumber,
                                     "WIDTH por HEIGHT excede el limite entero");
                }

                section = 2;
                continue;
            }

            std::string::size_type equal = line.find('=');
            if (equal == std::string::npos || equal == 0 ||
                equal == line.size() - 1 ||
                line.find('=', equal + 1) != std::string::npos) {
                return failParse(board, error, "META", lineNumber,
                                 "se esperaba CLAVE=VALOR");
            }

            std::string key = line.substr(0, equal);
            std::string value = line.substr(equal + 1);
            const char* names[8] = {
                "NAME", "WIDTH", "HEIGHT", "INITIAL_MOMENTUM",
                "HEURISTIC", "ORDER_POLICY",
                "SAFETY_TIME_SECONDS", "POOL_LIMIT"
            };

            int keyIndex = -1;
            for (int i = 0; i < 8; ++i) {
                if (key == names[i]) {
                    keyIndex = i;
                    break;
                }
            }

            if (keyIndex == -1) {
                return failParse(board, error, "META", lineNumber,
                                 ("clave desconocida: " + key).c_str());
            }
            if (metaSeen[keyIndex]) {
                return failParse(board, error, "META", lineNumber,
                                 ("clave repetida: " + key).c_str());
            }

            int* numericTargets[8] = {
                nullptr, &board->width, &board->height,
                &board->initialMomentum, nullptr, nullptr,
                &board->safetyTimeSeconds, &board->poolLimit
            };

            if (numericTargets[keyIndex] != nullptr) {
                int number = 0;
                if (!parseNonnegativeInteger(&value, &number)) {
                    return failParse(board, error, "META", lineNumber,
                                     ("entero invalido en " + key).c_str());
                }
                if ((keyIndex == 1 || keyIndex == 2 ||
                     keyIndex == 3 || keyIndex == 6 ||
                     keyIndex == 7) && number == 0) {
                    return failParse(board, error, "META", lineNumber,
                                     (key + " debe ser positivo").c_str());
                }
                *numericTargets[keyIndex] = number;
            }

            if (keyIndex == 0) {
                if (!isValidName(&value)) {
                    return failParse(board, error, "META", lineNumber,
                                     "NAME invalido");
                }
                board->name = value;
            }

            if (keyIndex == 4) {
                if (value != "ZERO" && value != "ORDEN" &&
                    value != "RAY" && value != "CUSTOM") {
                    return failParse(board, error, "META", lineNumber,
                                     "HEURISTIC invalida");
                }
                board->heuristicName = value;
            }

            if (keyIndex == 5) {
                if (value != "LEVEL" && value != "DEPTH" &&
                    value != "COST") {
                    return failParse(board, error, "META", lineNumber,
                                     "ORDER_POLICY invalida");
                }
                board->orderPolicyName = value;
            }

            metaSeen[keyIndex] = true;
            continue;
        }
        if (section == 2) {
            if (boardRows < board->height) {
                if (line.size() !=
                    static_cast<std::string::size_type>(board->width)) {
                    return failParse(board, error, "BOARD", lineNumber,
                                     "ancho de fila incorrecto");
                }

                for (std::string::size_type col = 0;
                     col < line.size(); ++col) {
                    char symbol = line[col];
                    int cell = boardRows * board->width +
                               static_cast<int>(col);

                    if (symbol == '.' || symbol == '#') {
                        board->terrain.push_back(symbol);
                        continue;
                    }

                    if (symbol == '*') {
                        if (board->goalPosition != -1) {
                            return failParse(board, error, "BOARD", lineNumber,
                                             "meta repetida");
                        }
                        board->goalPosition = cell;
                        board->terrain.push_back('*');
                        continue;
                    }

                    if (symbol == '@') {
                        if (board->initialPositions[0] != -1) {
                            return failParse(board, error, "BOARD", lineNumber,
                                             "robot @ repetido");
                        }
                        board->initialPositions[0] = cell;
                        board->terrain.push_back('.');
                        continue;
                    }

                    if (symbol >= '1' && symbol <= '9') {
                        int digit = symbol - '0';
                        if (board->initialPositions[digit] != -1) {
                            return failParse(board, error, "BOARD", lineNumber,
                                             "robot repetido");
                        }
                        board->initialPositions[digit] = cell;
                        board->terrain.push_back('.');
                        continue;
                    }

                    if (symbol >= 'A' && symbol <= 'Z') {
                        int group = symbol - 'A';
                        if (!board->gateGroups[group]) {
                            board->gateGroups[group] = true;
                            ++board->gateGroupCount;
                        }
                        ++board->gateCellCount;
                        board->terrain.push_back(symbol);
                        continue;
                    }

                    if (symbol >= 'a' && symbol <= 'z') {
                        int group = symbol - 'a';
                        board->switchGroups[group] = true;
                        ++board->switchCellCount;
                        board->terrain.push_back(symbol);
                        continue;
                    }

                    return failParse(board, error, "BOARD", lineNumber,
                                     (std::string("simbolo invalido: ") + symbol).c_str());
                }

                ++boardRows;
                continue;
            }

            if (line != "[FRICTION]") {
                return failParse(board, error, "BOARD", lineNumber,
                                 "se esperaba [FRICTION]");
            }

            if (board->initialPositions[0] == -1) {
                return failParse(board, error, "BOARD", lineNumber,
                                 "falta el robot @");
            }
            if (board->goalPosition == -1) {
                return failParse(board, error, "BOARD", lineNumber,
                                 "falta la meta *");
            }

            for (int group = 0; group < 26; ++group) {
                if (board->gateGroups[group] !=
                    board->switchGroups[group]) {
                    char letter = static_cast<char>('A' + group);
                    return failParse(board, error, "BOARD", lineNumber,
                                     (std::string("grupo sin pareja: ") + letter).c_str());
                }
            }

            board->robotSymbols[0] = '@';
            int nextRobot = 1;
            for (int digit = 1; digit <= 9; ++digit) {
                int position = board->initialPositions[digit];
                if (position != -1) {
                    board->robotSymbols[nextRobot] =
                        static_cast<char>('0' + digit);
                    board->initialPositions[nextRobot] = position;
                    ++nextRobot;
                }
            }
            board->robotCount = nextRobot;
            section = 3;
            continue;
        }
        if (section == 3) {
            if (frictionRows >= board->robotCount) {
                return failParse(board, error, "FRICTION", lineNumber,
                                 "sobran lineas de friccion");
            }

            if (line.size() < 3 || line[1] != '=' ||
                line.find('=', 2) != std::string::npos) {
                return failParse(board, error, "FRICTION", lineNumber,
                                 "se esperaba SIMBOLO=COEFICIENTE");
            }

            char expected = board->robotSymbols[frictionRows];
            if (line[0] != expected) {
                return failParse(board, error, "FRICTION", lineNumber,
                                     (std::string("se esperaba el robot ") + expected).c_str());
            }

            int friction = 0;
            std::string coefficient = line.substr(2);
            if (!parseNonnegativeInteger(&coefficient, &friction)) {
                return failParse(board, error, "FRICTION", lineNumber,
                                 "coeficiente invalido");
            }

            board->frictions[frictionRows] = friction;
            ++frictionRows;
            continue;
        }
    }

    if (file.bad()) {
        return failParse(board, error, "ARCHIVO", lineNumber + 1,
                         "error al leer el archivo");
    }

    if (section == 0) {
        return failParse(board, error, "ARCHIVO", lineNumber + 1,
                         "falta [META]");
    }
    if (section == 1) {
        return failParse(board, error, "META", lineNumber + 1,
                         "falta [BOARD]");
    }
    if (section == 2) {
        if (boardRows < board->height) {
            return failParse(board, error, "BOARD", lineNumber + 1,
                             "faltan filas del tablero");
        }
        return failParse(board, error, "BOARD", lineNumber + 1,
                         "falta [FRICTION]");
    }
    if (frictionRows < board->robotCount) {
        return failParse(board, error, "FRICTION", lineNumber + 1,
                         "faltan fricciones");
    }

    return board;
}
