#include "Heap.h"

// Inicializa la frontera vacia con un pool prestado y un comparador.
// ownerPool: pool prestado que posee los estados.
// comparator: funcion de prioridad.
// Retorno: Sin valor de retorno.
Heap::Heap(Pool* ownerPool, StateLess comparator)
    : pool(ownerPool),
      items(nullptr),
      count(0),
      capacity(0),
      less(comparator) {
}

// Libera el arreglo de punteros; no destruye los estados del pool.
// Retorno: Sin valor de retorno.
Heap::~Heap() {
    delete[] items; // El heap no es dueño de los State.
}

// Duplica la capacidad y mueve punteros conservando los objetos State en su sitio.
// Retorno: true si la reserva tiene exito.
bool Heap::grow() {
    if (capacity > INT_MAX / 2) {
        return false;
    }

    int newCapacity = (capacity == 0) ? 64 : capacity * 2;
    State** expanded = new (std::nothrow) State*[newCapacity];
    if (expanded == nullptr) {
        return false;
    }

    for (int i = 0; i < count; ++i) {
        expanded[i] = items[i];
    }

    delete[] items;
    items = expanded;
    capacity = newCapacity;
    return true;
}

// Consulta el estado de mayor prioridad sin extraerlo.
// Retorno: Puntero a la raiz, o nullptr si esta vacio.
State* Heap::peek() const {
    return (count == 0) ? nullptr : items[0];
}

// Consulta si no quedan elementos en la frontera.
// Retorno: true si count es cero.
bool Heap::isEmpty() const {
    return count == 0;
}

// Consulta el numero de punteros almacenados.
// Retorno: Cantidad de estados en open.
int Heap::getSize() const {
    return count;
}

// Consulta un elemento para planificar la poda.
// index: indice del arreglo.
// Retorno: Puntero prestado, o nullptr para un indice invalido.
State* Heap::getAt(int index) const {
    if (index < 0 || index >= count) {
        return nullptr;
    }
    return items[index];
}

// Aplica el comparador de la politica seleccionada.
// first: primer estado prestado.
// second: segundo estado prestado.
// Retorno: true si first debe preceder a second.
bool Heap::higherPriority(const State* first, const State* second) const {
    return less != nullptr && first != nullptr &&
           second != nullptr && less(first, second);
}

// Restaura el orden hacia la raiz y actualiza los indices guardados en State.
// index: indice del arreglo.
// Retorno: Ninguno.
void Heap::siftUp(int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (!less(items[index], items[parent])) {
            break;
        }

        State* temporary = items[index];
        items[index] = items[parent];
        items[parent] = temporary;
        items[index]->heapIndex = index;
        items[parent]->heapIndex = parent;
        index = parent;
    }
}

// Restaura el orden hacia las hojas y actualiza los indices guardados en State.
// index: indice del arreglo.
// Retorno: Ninguno.
void Heap::siftDown(int index) {
    while (index < count / 2) {
        int left = index * 2 + 1;
        int right = left + 1;
        int bestChild = left;

        if (right < count && less(items[right], items[left])) {
            bestChild = right;
        }
        if (!less(items[bestChild], items[index])) {
            break;
        }

        State* temporary = items[index];
        items[index] = items[bestChild];
        items[bestChild] = temporary;
        items[index]->heapIndex = index;
        items[bestChild]->heapIndex = bestChild;
        index = bestChild;
    }
}

// Inserta un puntero que aun no pertenece al heap.
// state: estado prestado que se consulta o modifica.
// Retorno: true si se inserta; false para un duplicado, dato invalido o falta de memoria.
bool Heap::push(State* state) {
    if (state == nullptr || less == nullptr ||
        state->heapIndex != -1) {
        return false;
    }

    if (count == capacity && !grow()) {
        return false;
    }

    items[count] = state;
    state->heapIndex = count;
    ++count;
    siftUp(count - 1);
    return true;
}

// Extrae el minimo y restaura el heap sin copiar objetos State.
// Retorno: Mejor estado, o nullptr si no hay elementos.
State* Heap::pop() {
    if (count == 0) {
        return nullptr;
    }

    State* best = items[0];
    best->heapIndex = -1;
    --count;

    if (count == 0) {
        items[0] = nullptr;
        return best;
    }

    items[0] = items[count];
    items[0]->heapIndex = 0;
    items[count] = nullptr;
    siftDown(0);
    return best;
}

// Quita un estado por su indice interno y reordena en O(log S).
// state: estado prestado que se consulta o modifica.
// Retorno: true si el puntero estaba presente.
bool Heap::remove(State* state) {
    if (state == nullptr || less == nullptr) {
        return false;
    }

    int index = state->heapIndex;
    if (index < 0 || index >= count || items[index] != state) {
        return false;
    }

    state->heapIndex = -1;
    --count;
    if (index == count) {
        items[count] = nullptr;
        return true;
    }

    items[index] = items[count];
    items[index]->heapIndex = index;
    items[count] = nullptr;

    if (index > 0 && less(items[index], items[(index - 1) / 2])) {
        siftUp(index);
    } else {
        siftDown(index);
    }
    return true;
}

// Reconstruye el orden tras cambios externos de prioridad.
// Retorno: Ninguno.
void Heap::reorder() {
    for (int index = count / 2 - 1; index >= 0; --index) {
        siftDown(index);
    }
}
