#ifndef CONFIGPARSER_H
#define CONFIGPARSER_H

#include <climits>
#include <fstream>
#include <sstream>
#include "Board.h"

// Valida un archivo de configuracion y entrega un Board nuevo o un error contextualizado.
class ConfigParser {
public:
    // Devuelve un Board nuevo, o nullptr si el archivo es inválido.
    // Si falla, escribe la causa en error.
    Board* load(const char* filePath, std::string* error) const;
};

#endif
