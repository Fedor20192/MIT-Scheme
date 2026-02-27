#include "object.h"
#include "error.h"
#include "helpers.h"

#include <vector>
#include <memory>

std::string Object::Serialize() const {
    throw RuntimeError("Object::Serialize");
}

ObjPtr Object::CalculateValue(const EnvPtr&) const {
    throw RuntimeError("Object::CalculateValue");
}

Object::operator bool() const {
    return true;
}

std::string Number::Serialize() const {
    return std::to_string(value_);
}

ObjPtr Number::CalculateValue(const EnvPtr&) const {
    return std::make_shared<Number>(value_);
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

ObjPtr Bool::CalculateValue(const EnvPtr&) const {
    return std::make_shared<Bool>(value_);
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

ObjPtr Symbol::CalculateValue(const EnvPtr& env) const {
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

void Cell::ChangeFirst(const ObjPtr& value) {
    obj_.first = value;
}

void Cell::ChangeSecond(const ObjPtr& value) {
    obj_.second = value;
}

Cell::Cell(const std::pair<std::optional<ObjPtr>, std::optional<ObjPtr>>& other) : obj_(other) {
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

ObjPtr Cell::CalculateValue(const EnvPtr& env) const {
    if (GetFirst() == nullptr) {
        throw RuntimeError("NullFirst");
    }

    const auto first_value = GetFirst()->CalculateValue(env);
    auto func = As<Function>(first_value);
    if (func == nullptr) {
        if (As<Symbol>(first_value)) {
            return std::const_pointer_cast<Object>(shared_from_this());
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
                func = As<Function>(std::make_shared<Symbol>("define_lambda")->CalculateValue(env));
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

Function::Function(const std::function<ObjPtr(const std::vector<ObjPtr>&, const EnvPtr&)>& func,
                   const std::optional<size_t> mi, const std::optional<size_t> ma)
    : function_(func), args_min_(mi), args_max_(ma) {
}

std::string Function::Serialize() const {
    return "Function";
}

ObjPtr Function::CalculateValue(const EnvPtr&) const {
    throw RuntimeError("Cannot calculate function with no arguments");
}

ObjPtr Function::CalculateValue(const std::vector<ObjPtr>& args, const EnvPtr& env) const {
    if ((args_min_.has_value() && args.size() < args_min_.value()) ||
        (args_max_.has_value() && args.size() > args_max_.value())) {
        throw RuntimeError("Invalid arguments");
    }

    return function_(args, env);
}

Environment::Environment(const std::shared_ptr<Environment>& parent) : up_env_(parent) {
}

Environment::Environment(const std::unordered_map<std::string, ObjPtr>& variables)
    : variables_(variables) {
}

bool Environment::HasLocal(const std::string& name) const {
    return variables_.contains(name);
}

std::optional<std::shared_ptr<Environment>> Environment::Lookup(const std::string& name) const {
    if (HasLocal(name)) {
        return std::const_pointer_cast<Environment>(shared_from_this());
    }
    auto now = up_env_.lock();
    while (now != nullptr) {
        if (now->HasLocal(name)) {
            return now;
        }
        now = now->up_env_.lock();
    }
    return std::nullopt;
}

std::optional<ObjPtr> Environment::GetValue(const std::string& name) const {
    const auto scope = Lookup(name);
    if (!scope.has_value()) {
        return std::nullopt;
    }
    const auto scope_ptr = scope.value();
    return scope_ptr->variables_.at(name);
}

void Environment::Define(const std::string& name, const ObjPtr& value) {
    variables_[name] = value;
}

void Environment::Set(const std::string& name, const ObjPtr& value) {
    if (HasLocal(name)) {
        variables_[name] = value;
        return;
    }
    if (const auto scope = Lookup(name); scope.has_value()) {
        scope.value()->Set(name, value);
        return;
    }
    throw NameError("Variable \"" + name + "\" not found");
}

void Environment::AddSon(Environment* son) {
    sons_[sons_ind_++] = son;
}

void Environment::RemoveSon(const Environment* son) {
    bool flag = true;
    while (flag) {
        flag = false;
        for (size_t i = 0; i < sons_ind_ && !flag; ++i) {
            if (sons_[i] != son) {
                continue;
            }
            flag = true;
            for (size_t j = i + 1; j < sons_ind_; ++j) {
                sons_[j - 1] = sons_[j];
                sons_[j] = nullptr;
            }
            --sons_ind_;
        }
    }
}

void Environment::Clear() {
    for (auto& [key, val] : variables_) {
        val.reset();
    }
    for (size_t i = 0; i < sons_ind_; ++i) {
        const auto son = sons_[i];
        son->Clear();
        sons_[i] = nullptr;
        delete son;
    }
}

Environment::~Environment() {
    if (up_env_.expired()) {
        return;
    }
    up_env_.lock()->RemoveSon(this);
}
