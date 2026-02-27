#include "object.h"
#include "error.h"
#include "helpers.h"

#include <vector>
#include <memory>

Number::Number(const int value) : value_(value) {
}

std::string Number::Serialize() const {
    return std::to_string(value_);
}

ObjPtr Number::CalculateValue() const {
    return std::make_shared<Number>(value_);
}

int Number::GetValue() const {
    return value_;
}

Bool::Bool(const bool value) : value_(value) {
}

Bool::Bool(const std::string& name) {
    value_ = false;
    if (name[1] == 't') {
        value_ = true;
    }
}

std::string Bool::Serialize() const {
    if (value_) {
        return "#t";
    }
    return "#f";
}

ObjPtr Bool::CalculateValue() const {
    return std::make_shared<Bool>(value_);
}

Symbol::Symbol(const std::string& value) : name_(value) {
}

const std::string& Symbol::GetName() const {
    return name_;
}

std::string Symbol::Serialize() const {
    return name_;
}

ObjPtr Symbol::CalculateValue() const {
    return helpers::NameToObject(name_);
}

ObjPtr Cell::GetFirst() const {
    return obj_.first.value_or(nullptr);
}

ObjPtr Cell::GetSecond() const {
    return obj_.second.value_or(nullptr);
}

std::optional<ObjPtr>& Cell::First() {
    return obj_.first;
}

std::optional<ObjPtr>& Cell::Second() {
    return obj_.second;
}

void Cell::UpdateFirst(ObjPtr&& ptr) {
    if (obj_.first.has_value()) {
        throw SyntaxError("Double write");
    }
    obj_.first = std::move(ptr);
}

void Cell::UpdateSecond(ObjPtr&& ptr) {
    if (obj_.second.has_value()) {
        throw SyntaxError("Double write");
    }
    obj_.second = std::move(ptr);
}

std::string Cell::Serialize() const {
    if (GetFirst() == nullptr) {
        return "()";
    }

    std::string result = "(";
    result += GetFirst()->Serialize();

    auto current = GetSecond();
    while (current != nullptr) {
        if (const auto cell = As<Cell>(current)) {
            if (cell->GetFirst() == nullptr) {
                break;
            }
            result += " " + cell->GetFirst()->Serialize();
            current = cell->GetSecond();
        } else {
            result += " . " + current->Serialize();
            break;
        }
    }
    return result + ")";
}

ObjPtr Cell::CalculateValue() const {
    if (GetFirst() == nullptr) {
        throw RuntimeError("NullFirst");
    }

    const auto first_value = GetFirst()->CalculateValue();
    const auto func = As<Function>(first_value);
    if (func == nullptr) {
        if (As<Symbol>(first_value)) {
            return std::const_pointer_cast<Object>(shared_from_this());
        }
        throw RuntimeError("Pair calculated");
    }

    std::vector<ObjPtr> args;

    if (GetFirst()->Serialize() == "quote") {
        if (const auto second = As<Cell>(GetSecond())) {
            args.push_back(second->GetFirst());
        } else {
            throw RuntimeError("Bebra");
        }
    } else if (GetSecond() != nullptr) {
        args = helpers::AstToVectorSerializer(GetSecond());
    }

    return func->CalculateValue(args);
}

std::string Function::Serialize() const {
    return "Function";
}

ObjPtr Function::CalculateValue() const {
    throw RuntimeError("Cannot calculate function with no arguments");
}

ObjPtr Function::CalculateValue(const std::vector<ObjPtr>& args) const {
    if ((args_min_.has_value() && args.size() < args_min_.value()) ||
        (args_max_.has_value() && args.size() > args_max_.value())) {
        throw RuntimeError("Invalid arguments");
    }

    return function_(args);
}
