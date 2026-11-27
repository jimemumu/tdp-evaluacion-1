#include "Pool.h"

// Prepara el directorio de bloques, espacios libres y marcas hasta maximumStates.
// maximumStates: limite de objetos State.
// Retorno: Sin valor de retorno; isReady informa si la reserva inicial fue posible.
Pool::Pool(int maximumStates)
    : blocks(nullptr),
      freeSlots(nullptr),
      active(nullptr),
      open(nullptr),
      all(nullptr),
      limit(maximumStates),
      maxBlocks(0),
      blockCount(0),
      allocatedCount(0),
      activeCount(0),
      freeCount(0),
      ready(false) {
    if (limit <= 0) {
        return;
    }

    maxBlocks = limit / blockSize;
    if (limit % blockSize != 0) {
        ++maxBlocks;
    }

    blocks = new (std::nothrow) State*[maxBlocks];
    freeSlots = new (std::nothrow) State*[limit];
    active = new (std::nothrow) unsigned char[limit];

    if (blocks == nullptr ||
        freeSlots == nullptr ||
        active == nullptr) {
        return;
    }

    for (int i = 0; i < maxBlocks; ++i) {
        blocks[i] = nullptr;
    }
    for (int i = 0; i < limit; ++i) {
        active[i] = 0;
    }

    ready = true;
}

// Destruye todos los bloques State[] y sus arrays auxiliares.
// Retorno: Sin valor de retorno; open y all son prestados.
Pool::~Pool() {
    for (int i = 0; i < blockCount; ++i) {
        delete[] blocks[i];
    }

    delete[] blocks;
    delete[] freeSlots;
    delete[] active;
}

// Reserva hasta 64 State consecutivos sin mover bloques anteriores.
// Retorno: true si agrego un bloque dentro del limite.
bool Pool::addBlock() {
    if (!ready || allocatedCount >= limit ||
        blockCount >= maxBlocks) {
        return false;
    }

    int amount = limit - allocatedCount;
    if (amount > blockSize) {
        amount = blockSize;
    }

    State* block = new (std::nothrow) State[amount];
    if (block == nullptr) {
        return false;
    }

    blocks[blockCount] = block;

    for (int i = 0; i < amount; ++i) {
        block[i].poolSlot = allocatedCount + i;
        freeSlots[freeCount++] = &block[i];
    }

    allocatedCount += amount;
    ++blockCount;
    return true;
}

// Invierte el comparador de open para elegir las peores hojas primero.
// first: primer estado prestado.
// second: segundo estado prestado.
// Retorno: true si first tiene menor prioridad que second.
bool Pool::isWorse(const State* first, const State* second) const {
    return open->higherPriority(second, first);
}

// Inserta un candidato en el heap temporal de victimas.
// candidates: heap temporal de punteros a victimas.
// count: cantidad de elementos del heap temporal.
// state: estado prestado que se consulta o modifica.
// Retorno: Ninguno; actualiza count.
void Pool::pushWorst(State** candidates, int* count,
                     State* state) const {
    int index = (*count)++;
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (!isWorse(state, candidates[parent])) {
            break;
        }
        candidates[index] = candidates[parent];
        index = parent;
    }
    candidates[index] = state;
}

// Extrae el peor candidato del heap temporal.
// candidates: heap temporal de punteros a victimas.
// count: cantidad de elementos del heap temporal.
// Retorno: Puntero candidato, o nullptr si no quedan.
State* Pool::popWorst(State** candidates, int* count) const {
    if (*count == 0) {
        return nullptr;
    }

    State* worst = candidates[0];
    State* last = candidates[--(*count)];
    int index = 0;
    while (index * 2 + 1 < *count) {
        int child = index * 2 + 1;
        if (child + 1 < *count &&
            isWorse(candidates[child + 1], candidates[child])) {
            ++child;
        }
        if (!isWorse(candidates[child], last)) {
            break;
        }
        candidates[index] = candidates[child];
        index = child;
    }
    if (*count > 0) {
        candidates[index] = last;
    }
    return worst;
}

// Planifica K hojas seguras excluyendo protectedState; luego retira victimas y reabre padres.
// protectedState: estado que esta en uso y no puede reciclarse durante esta reserva.
// Retorno: true si libero K espacios; false sin poda parcial si no existe un plan seguro.
bool Pool::reclaim(const State* protectedState) {
    if (open == nullptr || all == nullptr || open->isEmpty()) {
        return false;
    }

    const int size = open->getSize();
    const int target = static_cast<int>((2LL * size + 4) / 5);

    int* children = new (std::nothrow) int[allocatedCount];
    unsigned char* reopen =
        new (std::nothrow) unsigned char[allocatedCount];
    unsigned char* selected =
        new (std::nothrow) unsigned char[allocatedCount];
    unsigned char* inOpen =
        new (std::nothrow) unsigned char[allocatedCount];
    State** victims = new (std::nothrow) State*[target];
    State** candidates = new (std::nothrow) State*[size];

    if (children == nullptr || reopen == nullptr ||
        selected == nullptr || inOpen == nullptr ||
        victims == nullptr || candidates == nullptr) {
        delete[] children;
        delete[] reopen;
        delete[] selected;
        delete[] inOpen;
        delete[] victims;
        delete[] candidates;
        return false;
    }

    for (int i = 0; i < allocatedCount; ++i) {
        children[i] = 0;
        reopen[i] = 0;
        selected[i] = 0;
        inOpen[i] = 0;
    }

    for (int i = 0; i < allocatedCount; ++i) {
        if (!isActive(i)) {
            continue;
        }

        int parentSlot = indexOf(getStateAt(i)->getParent());
        if (isActive(parentSlot)) {
            ++children[parentSlot];
        }
    }

    for (int i = 0; i < size; ++i) {
        inOpen[indexOf(open->getAt(i))] = 1;
    }

    int candidateCount = 0;
    for (int i = 0; i < size; ++i) {
        State* state = open->getAt(i);
        if (state != protectedState && children[indexOf(state)] == 0) {
            pushWorst(candidates, &candidateCount, state);
        }
    }

    // Planificar antes de modificar las estructuras: si no hay K hojas
    // liberables sin tocar el estado en expansion, se informa falta
    // de memoria sin borrar parcialmente.
    int planned = 0;
    while (planned < target) {
        State* worst = popWorst(candidates, &candidateCount);

        if (worst == nullptr) {
            break;
        }

        State* parent = worst->getParent();
        int parentSlot = indexOf(parent);
        selected[indexOf(worst)] = 1;
        victims[planned++] = worst;

        if (isActive(parentSlot)) {
            --children[parentSlot];
            if (parent != protectedState &&
                children[parentSlot] == 0 &&
                inOpen[parentSlot] != 0 &&
                selected[parentSlot] == 0) {
                pushWorst(candidates, &candidateCount, parent);
            }
        }
    }

    if (planned != target) {
        delete[] children;
        delete[] reopen;
        delete[] selected;
        delete[] inOpen;
        delete[] victims;
        delete[] candidates;
        return false;
    }

    for (int i = 0; i < target; ++i) {
        State* worst = victims[i];
        State* parent = worst->getParent();
        int parentSlot = indexOf(parent);
        int worstSlot = indexOf(worst);

        if (!open->remove(worst)) {
            break;
        }
        inOpen[worstSlot] = 0;
        if (!all->erase(worst)) {
            open->push(worst);
            inOpen[worstSlot] = 1;
            break;
        }

        if (isActive(parentSlot) && selected[parentSlot] == 0) {
            reopen[parentSlot] = 1;
        }

        release(worst);
    }

    for (int i = 0; i < allocatedCount; ++i) {
        if (reopen[i] == 0 || !isActive(i)) {
            continue;
        }

        State* parent = getStateAt(i);
        if (inOpen[i] == 0) {
            open->push(parent);
            inOpen[i] = 1;
        }
    }

    delete[] children;
    delete[] reopen;
    delete[] selected;
    delete[] inOpen;
    delete[] victims;
    delete[] candidates;
    return freeCount >= target;
}

// Entrega un espacio libre; si hace falta agrega un bloque o intenta una poda segura.
// protectedState: estado que esta en uso y no puede reciclarse durante esta reserva.
// Retorno: State propiedad del pool, o nullptr si no puede reservar sin tocar protectedState.
State* Pool::create(const State* protectedState) {
    if (!ready) {
        return nullptr;
    }

    if (freeCount == 0 && !addBlock() && !reclaim(protectedState)) {
        return nullptr;
    }

    State* state = freeSlots[--freeCount];
    freeSlots[freeCount] = nullptr;
    active[state->poolSlot] = 1;
    ++activeCount;
    return state;
}

// Reinicia un estado activo y devuelve su espacio a la lista libre.
// state: estado prestado que se consulta o modifica.
// Retorno: true si el estado pertenecia al pool y estaba activo.
bool Pool::release(State* state) {
    int slot = indexOf(state);
    if (!isActive(slot)) {
        return false;
    }

    state->reset(nullptr, 0);
    active[slot] = 0;
    freeSlots[freeCount++] = state;
    --activeCount;
    return true;
}

// Consulta si se pudieron preparar los arrays de administracion.
// Retorno: true si el pool puede atender reservas.
bool Pool::isReady() const {
    return ready;
}

// Asocia open y all para coordinar la poda; no toma su propiedad.
// searchOpen: frontera prestada.
// generatedStates: tabla de configuraciones prestada.
// Retorno: Ninguno.
void Pool::attach(Heap* searchOpen, HashTable* generatedStates) {
    open = searchOpen;
    all = generatedStates;
}

// Consulta el maximo permitido de espacios.
// Retorno: POOL_LIMIT.
int Pool::getLimit() const {
    return limit;
}

// Consulta la cantidad de State fisicamente reservados.
// Retorno: Capacidad ya asignada en bloques.
int Pool::getAllocatedCount() const {
    return allocatedCount;
}

// Consulta los espacios actualmente ocupados.
// Retorno: Numero de estados activos.
int Pool::getActiveCount() const {
    return activeCount;
}

// Traduce un indice global al bloque estable y su desplazamiento.
// slotIndex: indice global del espacio dentro del pool.
// Retorno: Puntero al espacio, o nullptr si el indice es invalido.
State* Pool::getStateAt(int slotIndex) const {
    if (blocks == nullptr ||
        slotIndex < 0 || slotIndex >= allocatedCount) {
        return nullptr;
    }

    return &blocks[slotIndex / blockSize][slotIndex % blockSize];
}

// Verifica la identidad del espacio mediante poolSlot y su direccion.
// state: estado prestado que se consulta o modifica.
// Retorno: Indice global, o -1 si no es un estado de este pool.
int Pool::indexOf(const State* state) const {
    if (state == nullptr) {
        return -1;
    }

    int slot = state->poolSlot;
    if (slot < 0 || slot >= allocatedCount ||
        getStateAt(slot) != state) {
        return -1;
    }

    return slot;
}

// Comprueba rango y marca de ocupacion.
// slotIndex: indice global del espacio dentro del pool.
// Retorno: true si el espacio indicado esta activo.
bool Pool::isActive(int slotIndex) const {
    return active != nullptr &&
           slotIndex >= 0 &&
           slotIndex < allocatedCount &&
           active[slotIndex] != 0;
}
