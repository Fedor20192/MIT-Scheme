#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>

class Environment;

using EnvPtr = std::shared_ptr<Environment>;

class Object : public std::enable_shared_from_this<Object> {
public:
    virtual std::string Serialize() const;
    virtual std::shared_ptr<Object> CalculateValue(const EnvPtr&) const;

    virtual explicit operator bool() const;

    virtual ~Object() = default;
};

using ObjPtr = std::shared_ptr<Object>;

class Number final : public Object {
public:
    std::string Serialize() const override;
    ObjPtr CalculateValue(const EnvPtr&) const override;

    explicit Number(const int value) : value_(value) {
    }
    int GetValue() const;

private:
    int value_;
};

class Bool final : public Object {
public:
    Bool() = default;

    explicit Bool(const std::string&);
    explicit Bool(bool value);

    std::string Serialize() const override;
    ObjPtr CalculateValue(const EnvPtr&) const override;

    bool GetValue() const;

    explicit operator bool() const override;

private:
    bool value_;
};

class Symbol final : public Object {
public:
    std::string Serialize() const override;

    ObjPtr CalculateValue(const EnvPtr&) const override;

    explicit Symbol(const std::string&);

    const std::string& GetName() const;

private:
    std::string name_;
};

class BadNullObject final : public Object {};

class Cell final : public Object {
public:
    Cell() = default;
    explicit Cell(const std::pair<std::optional<ObjPtr>, std::optional<ObjPtr>>&);

    std::string Serialize() const override;
    ObjPtr CalculateValue(const EnvPtr&) const override;

    ObjPtr GetFirst() const;

    ObjPtr GetSecond() const;

    std::optional<ObjPtr>& First();
    std::optional<ObjPtr>& Second();

    void UpdateFirst(ObjPtr&&);
    void UpdateSecond(ObjPtr&&);
    void ChangeFirst(const ObjPtr&);
    void ChangeSecond(const ObjPtr&);

private:
    std::pair<std::optional<ObjPtr>, std::optional<ObjPtr>> obj_;
};

class Function final : public Object {
public:
    Function() = default;

    explicit Function(const std::function<ObjPtr(const std::vector<ObjPtr>&, const EnvPtr&)>&,
                      std::optional<size_t> mi = std::nullopt,
                      std::optional<size_t> ma = std::nullopt);

    std::string Serialize() const override;
    ObjPtr CalculateValue(const EnvPtr&) const override;

    ObjPtr CalculateValue(const std::vector<ObjPtr>&, const EnvPtr& env = nullptr) const;

private:
    std::function<ObjPtr(const std::vector<ObjPtr>&, const EnvPtr&)> function_;
    std::optional<size_t> args_min_;
    std::optional<size_t> args_max_;
};

class Environment : public std::enable_shared_from_this<Environment> {
public:
    explicit Environment(const std::shared_ptr<Environment>&);

    explicit Environment(const std::unordered_map<std::string, ObjPtr>& variables);

    bool HasLocal(const std::string&) const;

    std::optional<std::shared_ptr<Environment>> Lookup(const std::string&) const;

    std::optional<ObjPtr> GetValue(const std::string&) const;

    void Define(const std::string&, const ObjPtr&);

    void Set(const std::string&, const ObjPtr&);

    void AddSon(Environment*);

    void RemoveSon(const Environment*);

    void Clear();

    ~Environment();

private:
    std::unordered_map<std::string, ObjPtr> variables_;
    Environment* sons_[20000]{};
    std::weak_ptr<Environment> up_env_;
    size_t sons_ind_ = 0;
};

///////////////////////////////////////////////////////////////////////////////

// Runtime type checking and convertion.
// This can be helpful: https://en.cppreference.com/w/cpp/memory/shared_ptr/pointer_cast

template <class T>
std::shared_ptr<T> As(const ObjPtr& obj) {
    return std::dynamic_pointer_cast<T>(obj);
}

template <class T>
bool Is(const ObjPtr& obj) {
    return std::dynamic_pointer_cast<T>(obj) != nullptr;
}
