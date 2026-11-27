#include "HashTable.h"

// Inicializa un indice vacio asociado a un pool prestado.
// ownerPool: pool prestado que posee los estados.
// Retorno: Sin valor de retorno.
HashTable::HashTable(Pool* ownerPool)
    : pool(ownerPool),
      entries(nullptr),
      hashes(nullptr),
      flags(nullptr),
      capacity(0),
      count(0),
      deletedCount(0) {
}

// Libera entradas, hashes y marcas; no destruye los State.
// Retorno: Sin valor de retorno.
HashTable::~HashTable() {
    delete[] entries;
    delete[] hashes;
    delete[] flags;
    // Los State pertenecen a Pool, no a HashTable.
}

// Busca por hash y sondeo lineal, confirmando la configuracion completa.
// candidate: configuracion que se busca.
// Retorno: Unico State equivalente, o nullptr si no existe.
State* HashTable::find(const State* candidate) const {
    if (candidate == nullptr || capacity == 0) {
        return nullptr;
    }

    unsigned long long hash = candidate->configurationHash();
    int index = static_cast<int>(
        hash % static_cast<unsigned long long>(capacity));

    for (int probes = 0; probes < capacity; ++probes) {
        if (flags[index] == 0) {
            return nullptr;
        }

        if (flags[index] == 1 &&
            hashes[index] == hash &&
            entries[index]->sameConfiguration(candidate)) {
            return entries[index];
        }

        ++index;
        if (index == capacity) {
            index = 0;
        }
    }

    return nullptr;
}

// Consulta si la configuracion ya fue generada.
// candidate: configuracion que se busca.
// Retorno: true si find encuentra una equivalencia.
bool HashTable::contains(const State* candidate) const {
    return find(candidate) != nullptr;
}

// Consulta las entradas ocupadas, sin contar marcas de borrado.
// Retorno: Cantidad de configuraciones almacenadas.
int HashTable::getSize() const {
    return count;
}

// Vacia las marcas y punteros sin liberar los estados prestados.
// Retorno: Ninguno.
void HashTable::clear() {
    for (int i = 0; i < capacity; ++i) {
        entries[i] = nullptr;
        hashes[i] = 0;
        flags[i] = 0;
    }
    count = 0;
    deletedCount = 0;
}

// Reserva arrays nuevos y redistribuye punteros; conserva los State originales.
// newCapacity: capacidad solicitada.
// Retorno: true si pudo cambiar o limpiar la capacidad.
bool HashTable::rehash(int newCapacity) {
    if (newCapacity <= count) {
        return false;
    }

    State** newEntries = new (std::nothrow) State*[newCapacity];
    unsigned long long* newHashes =
        new (std::nothrow) unsigned long long[newCapacity];
    unsigned char* newFlags =
        new (std::nothrow) unsigned char[newCapacity];

    if (newEntries == nullptr || newHashes == nullptr ||
        newFlags == nullptr) {
        delete[] newEntries;
        delete[] newHashes;
        delete[] newFlags;
        return false;
    }

    for (int i = 0; i < newCapacity; ++i) {
        newEntries[i] = nullptr;
        newHashes[i] = 0;
        newFlags[i] = 0;
    }

    for (int i = 0; i < capacity; ++i) {
        if (flags[i] != 1) {
            continue;
        }

        unsigned long long hash = hashes[i];
        int target = static_cast<int>(
            hash % static_cast<unsigned long long>(newCapacity));

        while (newFlags[target] == 1) {
            ++target;
            if (target == newCapacity) {
                target = 0;
            }
        }

        newEntries[target] = entries[i];
        newHashes[target] = hash;
        newFlags[target] = 1;
    }

    delete[] entries;
    delete[] hashes;
    delete[] flags;

    entries = newEntries;
    hashes = newHashes;
    flags = newFlags;
    capacity = newCapacity;
    deletedCount = 0;
    return true;
}

// Inserta una configuracion nueva y crece o limpia marcas al alcanzar la carga limite.
// state: estado prestado que se consulta o modifica.
// Retorno: true si se inserta; false para repetidos o falta de memoria.
bool HashTable::insert(State* state) {
    if (state == nullptr || contains(state)) {
        return false;
    }

    if (capacity == 0 && !rehash(32)) {
        return false;
    }

    long long used =
        static_cast<long long>(count) + deletedCount + 1;

    if (used * 10 >= static_cast<long long>(capacity) * 7) {
        int newCapacity = capacity;

        if ((static_cast<long long>(count) + 1) * 10 >=
            static_cast<long long>(capacity) * 7) {
            if (capacity > INT_MAX / 2) {
                return false;
            }
            newCapacity = capacity * 2;
        }

        if (!rehash(newCapacity)) {
            return false;
        }
    }

    unsigned long long hash = state->configurationHash();
    int index = static_cast<int>(
        hash % static_cast<unsigned long long>(capacity));
    int target = -1;

    for (int probes = 0; probes < capacity; ++probes) {
        if (flags[index] == 2 && target == -1) {
            target = index;
        }

        if (flags[index] == 0) {
            if (target == -1) {
                target = index;
            }
            break;
        }

        ++index;
        if (index == capacity) {
            index = 0;
        }
    }

    if (target == -1) {
        return false;
    }
    if (flags[target] == 2) {
        --deletedCount;
    }

    entries[target] = state;
    hashes[target] = hash;
    flags[target] = 1;
    ++count;
    return true;
}

// Retira una configuracion y deja una marca que preserva las cadenas de sondeo.
// candidate: configuracion que se busca.
// Retorno: true si existia; no libera el objeto State.
bool HashTable::erase(const State* candidate) {
    if (candidate == nullptr || capacity == 0) {
        return false;
    }

    unsigned long long hash = candidate->configurationHash();
    int index = static_cast<int>(
        hash % static_cast<unsigned long long>(capacity));

    for (int probes = 0; probes < capacity; ++probes) {
        if (flags[index] == 0) {
            return false;
        }

        if (flags[index] == 1 &&
            hashes[index] == hash &&
            entries[index]->sameConfiguration(candidate)) {
            entries[index] = nullptr;
            hashes[index] = 0;
            flags[index] = 2;
            --count;
            ++deletedCount;
            return true;
        }

        ++index;
        if (index == capacity) {
            index = 0;
        }
    }

    return false;
}