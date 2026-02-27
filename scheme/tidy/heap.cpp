#include "heap.h"
#include "object.h"

std::unordered_set<Object*> Heap::object_ptrs{};
std::unordered_set<Object*> Heap::roots{};

void Heap::AddRoot(Object* root) {
    roots.insert(root);
}

void Heap::RemoveRoot(Object* root) {
    roots.erase(root);
}

void Heap::Clear() {
    std::unordered_set<Object*> visited{};
    for (Object* root : roots) {
        root->Mark(visited);
    }

    std::unordered_set<Object*> deleted;
    for (Object* object : object_ptrs) {
        if (!visited.contains(object)) {
            delete object;
            deleted.insert(object);
        }
    }
    for (Object* object : deleted) {
        object_ptrs.erase(object);
    }
}

Heap& Heap::GetHeap() {
    static Heap heap;
    return heap;
}
