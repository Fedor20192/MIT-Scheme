#pragma once

#include <functional>
#include <optional>
#include <string>
#include <unordered_map>

#include "heap.h"

class Environment;

using EnvPtr = Environment*;

class Object {
public:
    Object(const Object&) = delete;
    Object& operator=(const Object&) = delete;
    Object(Object&&) = delete;
    Object& operator=(Object&&) = delete;

    virtual std::string Serialize() const;
    virtual Object* CalculateValue(EnvPtr);
    // virtual Object* Clone() const;
    virtual explicit operator bool() const;
    virtual ~Object() = default;

protected:
    std::unordered_multiset<Object*> dependencies_;

    void AddDependency(Object*);
    void RemoveDependency(Object*);
    virtual void Mark(std::unordered_set<Object*>&);

    Object() = default;

    friend class Heap;
};

using ObjPtr = Object*;

class Number final : public Object {
public:
    std::string Serialize() const override;
    ObjPtr CalculateValue(EnvPtr) override;
    int GetValue() const;

private:
    explicit Number(const int value) : value_(value) {
    }
    int value_;
    friend class Heap;
};

class Bool final : public Object {
public:
    std::string Serialize() const override;
    ObjPtr CalculateValue(EnvPtr) override;

    bool GetValue() const;

    explicit operator bool() const override;

private:
    Bool() = default;
    explicit Bool(const std::string&);
    explicit Bool(bool value);
    bool value_;
    friend class Heap;
};

class Symbol final : public Object {
public:
    std::string Serialize() const override;

    ObjPtr CalculateValue(EnvPtr) override;

    const std::string& GetName() const;

private:
    Symbol() = default;
    explicit Symbol(const std::string&);
    std::string name_;
    friend class Heap;
};

class BadNullObject final : public Object {};

class Cell final : public Object {
public:
    std::string Serialize() const override;
    ObjPtr CalculateValue(EnvPtr) override;

    ObjPtr GetFirst() const;

    ObjPtr GetSecond() const;

    std::optional<ObjPtr> First() const;
    std::optional<ObjPtr> Second() const;

    void UpdateFirst(ObjPtr);
    void UpdateSecond(ObjPtr);
    void ChangeFirst(ObjPtr);
    void ChangeSecond(ObjPtr);

private:
    Cell() = default;
    explicit Cell(const std::pair<std::optional<ObjPtr>, std::optional<ObjPtr>>&);
    std::pair<std::optional<ObjPtr>, std::optional<ObjPtr>> obj_;
    friend class Heap;
};

class Function final : public Object {
public:
    std::string Serialize() const override;
    ObjPtr CalculateValue(EnvPtr) override;

    ObjPtr CalculateValue(const std::vector<ObjPtr>&, EnvPtr env = nullptr) const;

private:
    std::function<ObjPtr(const std::vector<ObjPtr>&, EnvPtr)> function_;
    std::optional<size_t> args_min_;
    std::optional<size_t> args_max_;

    Function() = default;

    explicit Function(const std::function<ObjPtr(const std::vector<ObjPtr>&, EnvPtr)>&,
                      std::optional<size_t> mi = std::nullopt,
                      std::optional<size_t> ma = std::nullopt,
                      const std::vector<ObjPtr>& closure_deps = {});

    friend class Heap;
};

class Environment final : public Object {
public:
    bool HasLocal(const std::string&) const;

    std::optional<Environment*> Lookup(const std::string&);

    std::optional<ObjPtr> GetValue(const std::string&);

    void Define(const std::string&, ObjPtr);

    void Set(const std::string&, ObjPtr);

    void Clear();

private:
    std::unordered_map<std::string, ObjPtr> variables_;
    Environment* up_env_;

    explicit Environment(Environment*);

    explicit Environment(const std::unordered_map<std::string, ObjPtr>& variables);
    friend class Heap;
};

///////////////////////////////////////////////////////////////////////////////

// Runtime type checking and convertion.
// This can be helpful: https://en.cppreference.com/w/cpp/memory/shared_ptr/pointer_cast

template <class T>
T* As(const ObjPtr obj) {
    return dynamic_cast<T*>(obj);
}

template <class T>
bool Is(const ObjPtr obj) {
    return dynamic_cast<T*>(obj) != nullptr;
}
