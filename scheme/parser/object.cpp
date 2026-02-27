#include "object.h"
#include "error.h"

Number::Number(const int value) : value_(value) {
}

int Number::GetValue() const {
    return value_;
}

Symbol::Symbol(const std::string& value) : name_(value) {
}

const std::string& Symbol::GetName() const {
    return name_;
}

std::shared_ptr<Object> Cell::GetFirst() const {
    return obj_.first.value_or(nullptr);
}

std::shared_ptr<Object> Cell::GetSecond() const {
    return obj_.second.value_or(nullptr);
}

std::optional<std::shared_ptr<Object>>& Cell::First() {
    return obj_.first;
}

std::optional<std::shared_ptr<Object>>& Cell::Second() {
    return obj_.second;
}

void Cell::UpdateFirst(std::shared_ptr<Object>&& ptr) {
    if (obj_.first.has_value()) {
        throw SyntaxError("Double write");
    }
    obj_.first = std::move(ptr);
}

void Cell::UpdateSecond(std::shared_ptr<Object>&& ptr) {
    if (obj_.second.has_value()) {
        throw SyntaxError("Double write");
    }
    obj_.second = std::move(ptr);
}
