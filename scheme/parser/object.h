#pragma once

#include <memory>
#include <optional>
#include <string>

class Object : public std::enable_shared_from_this<Object> {
public:
    virtual ~Object() = default;
};

class Number final : public Object {
public:
    explicit Number(int value);
    int GetValue() const;

private:
    int value_;
};

class Symbol final : public Object {
public:
    explicit Symbol(const std::string& value);
    const std::string& GetName() const;

private:
    std::string name_;
};

class Cell final : public Object {
public:
    Cell() = default;

    std::shared_ptr<Object> GetFirst() const;
    std::shared_ptr<Object> GetSecond() const;

    std::optional<std::shared_ptr<Object>>& First();
    std::optional<std::shared_ptr<Object>>& Second();

    void UpdateFirst(std::shared_ptr<Object>&&);
    void UpdateSecond(std::shared_ptr<Object>&&);

private:
    std::pair<std::optional<std::shared_ptr<Object>>, std::optional<std::shared_ptr<Object>>> obj_;
};

///////////////////////////////////////////////////////////////////////////////

// Runtime type checking and conversion.
// This can be helpful: https://en.cppreference.com/w/cpp/memory/shared_ptr/pointer_cast

template <class T>
std::shared_ptr<T> As(const std::shared_ptr<Object>& obj) {
    return std::dynamic_pointer_cast<T>(obj);
}

template <class T>
bool Is(const std::shared_ptr<Object>& obj) {
    return std::dynamic_pointer_cast<T>(obj) != nullptr;
}
