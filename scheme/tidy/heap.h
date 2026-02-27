#pragma once

#include <type_traits>
#include <unordered_set>
#include <utility>

class Object;

class Heap {
public:
    static Heap& GetHeap();

    template <typename T, typename... Args, typename = std::enable_if<std::is_base_of_v<Object, T>>>
    static T* Make(Args&&... args) {
        const auto ptr = new T(std::forward<Args>(args)...);
        object_ptrs.insert(ptr);
        return ptr;
    }

    static void AddRoot(Object* root);
    static void RemoveRoot(Object* root);
    static void Clear();

    Heap(const Heap&) = delete;
    Heap(Heap&&) = delete;
    Heap& operator=(const Heap&) = delete;
    Heap& operator=(Heap&&) = delete;

private:
    static std::unordered_set<Object*> object_ptrs;
    static std::unordered_set<Object*> roots;

    Heap() = default;
};