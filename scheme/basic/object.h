#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>

class Object : public std::enable_shared_from_this<Object> {
public:
    virtual std::string Serialize() const = 0;
    virtual std::shared_ptr<Object> CalculateValue() const = 0;
    virtual ~Object() = default;
};

using ObjPtr = std::shared_ptr<Object>;

class Number final : public Object {
public:
    std::string Serialize() const override;
    ObjPtr CalculateValue() const override;

    explicit Number(int value);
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
    ObjPtr CalculateValue() const override;

    bool GetValue() const {
        return value_;
    }

private:
    bool value_;
};

class Symbol final : public Object {
public:
    std::string Serialize() const override;
    ObjPtr CalculateValue() const override;

    explicit Symbol(const std::string& value);
    const std::string& GetName() const;

private:
    std::string name_;
};

class Cell final : public Object {
public:
    Cell() = default;
    explicit Cell(const std::pair<std::optional<ObjPtr>, std::optional<ObjPtr>>& other) {
        obj_ = other;
    }

    std::string Serialize() const override;
    ObjPtr CalculateValue() const override;

    ObjPtr GetFirst() const;
    ObjPtr GetSecond() const;

    std::optional<ObjPtr>& First();
    std::optional<ObjPtr>& Second();

    void UpdateFirst(ObjPtr&&);
    void UpdateSecond(ObjPtr&&);

private:
    std::pair<std::optional<ObjPtr>, std::optional<ObjPtr>> obj_;
};

class Function final : public Object {
public:
    Function() = default;

    explicit Function(const std::function<ObjPtr(std::vector<ObjPtr>)>& func,
                      const std::optional<size_t> mi = std::nullopt,
                      const std::optional<size_t> ma = std::nullopt)
        : function_(func), args_min_(mi), args_max_(ma) {
    }

    std::string Serialize() const override;
    ObjPtr CalculateValue() const override;

    ObjPtr CalculateValue(const std::vector<ObjPtr>&) const;

private:
    std::function<ObjPtr(std::vector<ObjPtr>)> function_;
    std::optional<size_t> args_min_;
    std::optional<size_t> args_max_;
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
