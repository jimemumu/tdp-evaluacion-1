#include "../src/Pool.h"
#include "../src/State.h"
#include "../src/Heap.h"
#include "../src/HashTable.h"

#include <cassert>
#include <iostream>

static bool lowerScore(const State* first, const State* second) {
    return first->getF() < second->getF();
}

int main() {
    Pool invalid(0);
    assert(!invalid.isReady());
    assert(invalid.create() == nullptr);

    Pool pool(130);
    assert(pool.isReady());
    assert(pool.getLimit() == 130);
    assert(pool.getAllocatedCount() == 0);

    State* states[130];

    for (int i = 0; i < 130; ++i) {
        states[i] = pool.create();
        assert(states[i] != nullptr);
        assert(pool.indexOf(states[i]) >= 0);
        assert(pool.isActive(pool.indexOf(states[i])));

        if (i == 0) {
            states[i]->setScores(7, 3, 1);
        }
    }

    assert(pool.getAllocatedCount() == 130);
    assert(pool.getActiveCount() == 130);
    assert(pool.create() == nullptr);

    // Crear más bloques no debe mover el primer estado.
    assert(states[0]->getG() == 7);
    assert(pool.getStateAt(pool.indexOf(states[0])) == states[0]);

    State outside;
    assert(pool.indexOf(&outside) == -1);
    assert(!pool.release(&outside));
    assert(!pool.release(nullptr));

    State* reusable = states[1];
    assert(pool.release(reusable));
    assert(!pool.release(reusable));
    assert(pool.getActiveCount() == 129);

    State* reused = pool.create();
    assert(reused == reusable);
    assert(pool.getActiveCount() == 130);

    for (int i = 0; i < 130; ++i) {
        assert(pool.release(states[i]));
    }

    assert(pool.getActiveCount() == 0);
    assert(pool.getAllocatedCount() == 130);

    {
        Pool capped(10);
        Heap frontier(&capped, lowerScore);
        HashTable seen(&capped);
        capped.attach(&frontier, &seen);

        State* root = capped.create();
        assert(root != nullptr);
        root->reset(nullptr, 1);
        root->setPosition(0, 0);
        root->setScores(0, 0, 0);
        assert(seen.insert(root));

        State* branch[10] = {};
        for (int i = 1; i <= 9; ++i) {
            branch[i] = capped.create();
            assert(branch[i] != nullptr);
            branch[i]->reset(nullptr, 1);
            branch[i]->setPosition(0, i);
            branch[i]->setScores(i, 0, 0);
            branch[i]->setParent(root);
            assert(seen.insert(branch[i]));
            assert(frontier.push(branch[i]));
        }

        branch[1]->setParent(branch[9]);

        State* fresh = capped.create();
        assert(fresh != nullptr);
        assert(capped.getActiveCount() == 7);
        assert(seen.getSize() == 6);
        assert(frontier.getSize() == 6);
        assert(capped.isActive(capped.indexOf(root)));
        assert(capped.isActive(capped.indexOf(branch[9])));
        assert(branch[1]->getParent() == branch[9]);

        State probe;
        probe.reset(nullptr, 1);
        for (int i = 5; i <= 8; ++i) {
            probe.setPosition(0, i);
            assert(!seen.contains(&probe));
        }
    }

    {
        Pool protectedPool(2);
        Heap frontier(&protectedPool, lowerScore);
        HashTable seen(&protectedPool);
        protectedPool.attach(&frontier, &seen);

        State* parent = protectedPool.create();
        State* child = protectedPool.create();
        assert(parent != nullptr && child != nullptr);
        parent->reset(nullptr, 1);
        child->reset(nullptr, 1);
        parent->setPosition(0, 0);
        child->setPosition(0, 1);
        child->setParent(parent);
        assert(seen.insert(parent));
        assert(seen.insert(child));
        assert(frontier.push(parent));

        // El unico nodo de open es ancestro de un nodo conservado.
        // No se puede liberar K=1 sin romper la cadena de padres.
        assert(protectedPool.create() == nullptr);
        assert(protectedPool.getActiveCount() == 2);
        assert(frontier.getSize() == 1);
        assert(seen.getSize() == 2);
    }

    {
        Pool chainPool(6);
        Heap frontier(&chainPool, lowerScore);
        HashTable seen(&chainPool);
        chainPool.attach(&frontier, &seen);

        State* parent = nullptr;
        State* chain[6] = {};
        for (int i = 0; i < 6; ++i) {
            chain[i] = chainPool.create();
            assert(chain[i] != nullptr);
            chain[i]->reset(nullptr, 1);
            chain[i]->setPosition(0, i);
            chain[i]->setScores(6 - i, 0, 0);
            chain[i]->setParent(parent);
            assert(seen.insert(chain[i]));
            if (i > 0) {
                assert(frontier.push(chain[i]));
            }
            parent = chain[i];
        }

        // Al quitar la ultima hoja, su padre pasa a ser liberable.
        State* fresh = chainPool.create();
        assert(fresh != nullptr);
        assert(chainPool.getActiveCount() == 5);
        assert(seen.getSize() == 4);
        assert(frontier.getSize() == 3);
        assert(fresh == chain[4]);
        assert(!chainPool.isActive(chainPool.indexOf(chain[5])));
        assert(chainPool.isActive(chainPool.indexOf(chain[3])));
    }

    {
        Pool pinnedLeafPool(1);
        Heap frontier(&pinnedLeafPool, lowerScore);
        HashTable seen(&pinnedLeafPool);
        pinnedLeafPool.attach(&frontier, &seen);

        State* current = pinnedLeafPool.create();
        assert(current != nullptr);
        current->reset(nullptr, 1);
        current->setPosition(0, 7);
        current->setScores(3, 2, 1);
        current->setGenerationOrder(9);
        assert(seen.insert(current));
        assert(frontier.push(current));

        // Incluso una hoja ya reabierta sigue en uso durante la expansion.
        assert(pinnedLeafPool.create(current) == nullptr);
        assert(current->getPosition(0) == 7);
        assert(current->getG() == 3);
        assert(current->getGenerationOrder() == 9);
        assert(pinnedLeafPool.getActiveCount() == 1);
        assert(frontier.peek() == current);
        assert(seen.find(current) == current);

        // La proteccion dura solo esta reserva; sin ella se puede reciclar.
        assert(pinnedLeafPool.create() == current);
        assert(frontier.isEmpty());
        assert(seen.getSize() == 0);
    }

    {
        Pool expandingPool(3);
        Heap frontier(&expandingPool, lowerScore);
        HashTable seen(&expandingPool);
        expandingPool.attach(&frontier, &seen);

        State* root = expandingPool.create();
        State* current = expandingPool.create();
        State* child = expandingPool.create();
        assert(root != nullptr && current != nullptr && child != nullptr);
        State* states[3] = {root, current, child};
        for (int i = 0; i < 3; ++i) {
            states[i]->reset(nullptr, 1);
            states[i]->setPosition(0, i);
            states[i]->setScores(i, 0, 0);
            assert(seen.insert(states[i]));
            assert(frontier.push(states[i]));
        }
        current->setParent(root);
        child->setParent(current);

        // S=3 exige K=2. Quitar child volveria hoja a current, pero este
        // sigue protegido. No hay dos victimas seguras: no se borra ninguna.
        assert(expandingPool.create(current) == nullptr);
        assert(expandingPool.getActiveCount() == 3);
        assert(frontier.getSize() == 3);
        assert(seen.getSize() == 3);
        assert(current->getPosition(0) == 1);
        assert(current->getParent() == root);
        assert(child->getParent() == current);
        assert(seen.find(root) == root);
        assert(seen.find(current) == current);
        assert(seen.find(child) == child);
    }

    {
        Pool safePrunePool(4);
        Heap frontier(&safePrunePool, lowerScore);
        HashTable seen(&safePrunePool);
        safePrunePool.attach(&frontier, &seen);

        State* root = safePrunePool.create();
        State* current = safePrunePool.create();
        State* firstVictim = safePrunePool.create();
        State* secondVictim = safePrunePool.create();
        State* states[4] = {root, current, firstVictim, secondVictim};
        for (int i = 0; i < 4; ++i) {
            assert(states[i] != nullptr);
            states[i]->reset(nullptr, 1);
            states[i]->setPosition(0, i);
            states[i]->setScores(i, 0, 0);
            assert(seen.insert(states[i]));
            if (i > 0) {
                states[i]->setParent(root);
                assert(frontier.push(states[i]));
            }
        }
        current->setScores(100, 0, 0);
        frontier.reorder();

        // La peor hoja esta protegida. Si hay K alternativas seguras,
        // la reserva debe tener exito y conservar current intacto.
        State* fresh = safePrunePool.create(current);
        assert(fresh != nullptr && fresh != current && fresh != root);
        assert(current->getPosition(0) == 1);
        assert(current->getG() == 100);
        assert(current->getParent() == root);
        assert(seen.find(current) == current);
        assert(seen.find(root) == root);
        assert(seen.getSize() == 2);
        assert(frontier.getSize() == 2);
        assert(safePrunePool.getActiveCount() == 3);
    }

    std::cout << "TestPool: todas las pruebas pasaron\n";
    return 0;
}
