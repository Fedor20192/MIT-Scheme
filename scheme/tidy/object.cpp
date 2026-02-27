#include "object.h"
#include "error.h"
#include "helpers.h"

#include <vector>

void Object::AddDependency(Object* obj) {
    if (obj != nullptr) {
        dependencies_.insert(obj);
    }
}

void Object::RemoveDependency(Object* obj) {
    if (dependencies_.contains(obj)) {
        dependencies_.erase(dependencies_.find(obj));
    }
}

void Object::Mark(std::unordered_set<Object*>& visited) {
    visited.insert(this);
    for (Object* obj : dependencies_) {
        if (!visited.contains(obj)) {
            obj->Mark(visited);
        }
    }
}

std::string Object::Serialize() const {
    throw RuntimeError("Object::Serialize");
}

ObjPtr Object::CalculateValue(EnvPtr) {
    throw RuntimeError("Object::CalculateValue");
}

Object::operator bool() const {
    return true;
}

std::string Number::Serialize() const {
    return std::to_string(value_);
}

ObjPtr Number::CalculateValue(EnvPtr) {
    return Heap::Make<Number>(value_);
}

int Number::GetValue() const {
    return value_;
}

Bool::Bool(const std::string& name) {
    value_ = false;
    if (name[1] == 't') {
        value_ = true;
    }
}

Bool::Bool(const bool value) : value_(value) {
}

ObjPtr Bool::CalculateValue(EnvPtr) {
    return Heap::Make<Bool>(value_);
}

bool Bool::GetValue() const {
    return value_;
}

Bool::operator bool() const {
    return value_;
}

std::string Bool::Serialize() const {
    if (value_) {
        return "#t";
    }
    return "#f";
}

std::string Symbol::Serialize() const {
    return name_;
}

ObjPtr Symbol::CalculateValue(const EnvPtr env) {
    if (const auto value = env->GetValue(name_); value.has_value()) {
        return value.value();
    }
    return helpers::NameToObject(name_, env);
}

Symbol::Symbol(const std::string& name) : name_(name) {
}

const std::string& Symbol::GetName() const {
    return name_;
}

void Cell::UpdateFirst(ObjPtr ptr) {
    if (obj_.first.has_value()) {
        throw SyntaxError("Double write");
    }
    obj_.first = ptr;
    AddDependency(ptr);
}

void Cell::UpdateSecond(ObjPtr ptr) {
    if (obj_.second.has_value()) {
        throw SyntaxError("Double write");
    }
    obj_.second = ptr;
    AddDependency(ptr);
}

void Cell::ChangeFirst(ObjPtr value) {
    RemoveDependency(obj_.first.value_or(nullptr));
    obj_.first = value;
    AddDependency(value);
}

void Cell::ChangeSecond(ObjPtr value) {
    RemoveDependency(obj_.second.value_or(nullptr));
    obj_.second = value;
    AddDependency(value);
}

Cell::Cell(const std::pair<std::optional<ObjPtr>, std::optional<ObjPtr>>& other) : obj_(other) {
    if (obj_.first.has_value()) {
        AddDependency(obj_.first.value());
    }
    if (obj_.second.has_value()) {
        AddDependency(obj_.second.value());
    }
}

ObjPtr Cell::GetFirst() const {
    return obj_.first.value_or(nullptr);
}

ObjPtr Cell::GetSecond() const {
    return obj_.second.value_or(nullptr);
}

std::optional<ObjPtr> Cell::First() const {
    return obj_.first;
}

std::optional<ObjPtr> Cell::Second() const {
    return obj_.second;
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

ObjPtr Cell::CalculateValue(const EnvPtr env) {
    if (GetFirst() == nullptr) {
        throw RuntimeError("NullFirst");
    }

    const auto first_value = GetFirst()->CalculateValue(env);
    auto func = As<Function>(first_value);
    if (func == nullptr) {
        if (As<Symbol>(first_value)) {
            return As<Object>(this);
        }
        throw RuntimeError("Pair calculated");
    }

    std::vector<ObjPtr> args;

    if (const auto func_name = GetFirst()->Serialize(); func_name == "quote") {
        if (const auto second = As<Cell>(GetSecond())) {
            args.push_back(second->GetFirst());
        } else {
            throw RuntimeError("Bad quote");
        }
    } else if (func_name == "if" || func_name == "lambda") {
        args = helpers::AstToVectorSerializer(GetSecond(), env, false);
    } else if (func_name == "define") {
        if (const auto second = As<Cell>(GetSecond())) {
            args.push_back(second->GetFirst());
            std::vector<ObjPtr> result_arg;
            if (Is<Symbol>(second->GetFirst())) {
                result_arg = helpers::AstToVectorSerializer(second->GetSecond(), env);
            } else if (Is<Cell>(second->GetFirst())) {
                func = As<Function>(Heap::Make<Symbol>("define_lambda")->CalculateValue(env));
                result_arg = helpers::AstToVectorSerializer(second->GetSecond(), env, false);
            } else {
                throw SyntaxError("Bad define");
            }
            args.insert(args.end(), result_arg.begin(), result_arg.end());
        }
    } else if (func_name == "set!") {
        if (const auto second = As<Cell>(GetSecond())) {
            args.push_back(second->GetFirst());
            std::vector<ObjPtr> result_arg =
                helpers::AstToVectorSerializer(second->GetSecond(), env);
            args.insert(args.end(), result_arg.begin(), result_arg.end());
        }
        if (args.size() != 2) {
            throw SyntaxError("Bad set");
        }
    } else if (GetSecond() != nullptr) {
        args = helpers::AstToVectorSerializer(GetSecond(), env);
    }

    return func->CalculateValue(args, env);
}

Function::Function(const std::function<ObjPtr(const std::vector<ObjPtr>&, EnvPtr)>& func,
                   const std::optional<size_t> mi, const std::optional<size_t> ma,
                   const std::vector<ObjPtr>& closure_deps)
    : function_(func), args_min_(mi), args_max_(ma) {
    for (const auto dep : closure_deps) {
        AddDependency(dep);
    }
}

std::string Function::Serialize() const {
    return "Function";
}

ObjPtr Function::CalculateValue(const EnvPtr) {
    throw RuntimeError("Cannot calculate function with no arguments");
}

ObjPtr Function::CalculateValue(const std::vector<ObjPtr>& args, const EnvPtr env) const {
    if ((args_min_.has_value() && args.size() < args_min_.value()) ||
        (args_max_.has_value() && args.size() > args_max_.value())) {
        throw RuntimeError("Invalid arguments");
    }

    return function_(args, env);
}

Environment::Environment(Environment* parent) : up_env_(parent) {
}

Environment::Environment(const std::unordered_map<std::string, ObjPtr>& variables)
    : variables_(variables), up_env_(nullptr) {
    for (const auto& [key, val] : variables) {
        AddDependency(val);
    }
}

bool Environment::HasLocal(const std::string& name) const {
    return variables_.contains(name);
}

std::optional<Environment*> Environment::Lookup(const std::string& name) {
    if (HasLocal(name)) {
        return this;
    }
    auto now = up_env_;
    while (now != nullptr) {
        if (now->HasLocal(name)) {
            return now;
        }
        now = now->up_env_;
    }
    return std::nullopt;
}

std::optional<ObjPtr> Environment::GetValue(const std::string& name) {
    const auto scope = Lookup(name);
    if (!scope.has_value()) {
        return std::nullopt;
    }
    const auto scope_ptr = scope.value();
    return scope_ptr->variables_.at(name);
}

void Environment::Define(const std::string& name, const ObjPtr value) {
    RemoveDependency(variables_[name]);
    variables_[name] = value;
    AddDependency(value);
}

void Environment::Set(const std::string& name, const ObjPtr value) {
    if (HasLocal(name)) {
        RemoveDependency(variables_[name]);
        variables_[name] = value;
        AddDependency(value);
        return;
    }
    if (const auto scope = Lookup(name); scope.has_value()) {
        scope.value()->Set(name, value);
        return;
    }
    throw NameError("Variable \"" + name + "\" not found");
}