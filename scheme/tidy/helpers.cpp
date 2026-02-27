#include "helpers.h"
#include "error.h"
#include "heap.h"

#include <optional>

namespace helpers {
std::vector<ObjPtr> AstToVectorSerializer(const ObjPtr obj, const EnvPtr env,
                                          const bool need_calculate) {
    std::vector<ObjPtr> result;
    ObjPtr now = obj;

    while (const auto now_cell = As<Cell>(now)) {
        if (now_cell->GetFirst() == nullptr && need_calculate) {
            throw RuntimeError("Empty cell");
        }

        if (need_calculate) {
            try {
                result.push_back(now_cell->GetFirst()->CalculateValue(env));
            } catch (...) {
                result.push_back(Heap::Make<BadNullObject>());
            }
        } else {
            result.push_back(now_cell->GetFirst());
        }

        now = now_cell->GetSecond();
    }
    return result;
}

ObjPtr Quote(const std::vector<ObjPtr>& args, EnvPtr) {
    return args[0];
}

ObjPtr IsNumber(const std::vector<ObjPtr>& args, EnvPtr) {
    return Heap::Make<Bool>(Is<Number>(args[0]));
}

template <typename CompareFunction>
std::function<ObjPtr(const std::vector<ObjPtr>&, EnvPtr)> GetCmpLambda(CompareFunction cmp) {
    return [cmp](const std::vector<ObjPtr>& args, EnvPtr) {
        for (size_t i = 0; i < args.size(); ++i) {
            if (!Is<Number>(args[i])) {
                throw RuntimeError("No int in compare");
            }
            if (i == 0) {
                continue;
            }
            const auto prev = As<Number>(args[i - 1]);
            if (const auto now = As<Number>(args[i]); !cmp(prev->GetValue(), now->GetValue())) {
                return Heap::Make<Bool>(false);
            }
        }
        return Heap::Make<Bool>(true);
    };
}

template <typename ArithmeticFunction>
std::function<ObjPtr(const std::vector<ObjPtr>&, EnvPtr)> GetArithmeticLambda(
    const std::optional<int> default_value, ArithmeticFunction func) {
    return [=](const std::vector<ObjPtr>& args, EnvPtr) {
        if (args.empty()) {
            if (default_value.has_value()) {
                return Heap::Make<Number>(default_value.value());
            }
            throw RuntimeError("No default args");
        }

        Number* res;
        for (size_t i = 0; i < args.size(); ++i) {
            if (!Is<Number>(args[i])) {
                throw RuntimeError("No int in arithmetic");
            }
            if (i == 0) {
                res = As<Number>(args[0]);
                continue;
            }
            const auto now = As<Number>(args[i]);
            res = Heap::Make<Number>(func(res->GetValue(), now->GetValue()));
        }
        return res;
    };
}

ObjPtr Abs(const std::vector<ObjPtr>& args, EnvPtr) {
    if (const auto val = As<Number>(args[0])) {
        return Heap::Make<Number>(std::abs(val->GetValue()));
    }
    throw RuntimeError("No int in abs");
}

ObjPtr IsBoolean(const std::vector<ObjPtr>& args, EnvPtr) {
    return Heap::Make<Bool>(Is<Bool>(args[0]));
}

ObjPtr Not(const std::vector<ObjPtr>& args, EnvPtr) {
    if (args[0] == nullptr || *args[0]) {
        return Heap::Make<Bool>(false);
    }
    return Heap::Make<Bool>(true);
}

ObjPtr IsPair(const std::vector<ObjPtr>& args, EnvPtr) {
    if (const auto val = As<Cell>(args[0]);
        val->GetFirst() != nullptr && val->GetSecond() != nullptr) {
        return Heap::Make<Bool>(true);
    }
    return Heap::Make<Bool>(false);
}

ObjPtr IsNull(const std::vector<ObjPtr>& args, const EnvPtr) {
    if (const auto val = As<Cell>(args[0]);
        val->GetFirst() == nullptr || val->GetSecond() == nullptr) {
        return Heap::Make<Bool>(true);
    }
    return Heap::Make<Bool>(false);
}

ObjPtr IsList(const std::vector<ObjPtr>& args, const EnvPtr env) {
    if (args[0] == nullptr) {
        return Heap::Make<Bool>(true);
    }

    if (!Is<Cell>(args[0])) {
        return Heap::Make<Bool>(false);
    }

    const auto cell = As<Cell>(args[0]);

    if (cell->GetFirst() == nullptr && cell->GetSecond() == nullptr) {
        return Heap::Make<Bool>(true);
    }
    return Heap::Make<Bool>(As<Bool>(IsList({cell->GetSecond()}, env))->GetValue());
}

ObjPtr ConstructPair(const std::vector<ObjPtr>& args, EnvPtr) {
    return Heap::Make<Cell>(std::make_pair(args[0], args[1]));
}

ObjPtr And(const std::vector<ObjPtr>& args, EnvPtr) {
    if (args.empty()) {
        return Heap::Make<Bool>(true);
    }
    for (size_t i = 0; i < args.size(); ++i) {
        if (args[i] != nullptr && !*args[i]) {
            return Heap::Make<Bool>(false);
        }
    }
    return args.back();
}

ObjPtr Or(const std::vector<ObjPtr>& args, EnvPtr) {
    if (args.empty()) {
        return Heap::Make<Bool>(false);
    }
    for (size_t i = 0; i < args.size(); ++i) {
        if (args[i] == nullptr || *args[i]) {
            return args[i];
        }
    }
    return args.back();
}

template <bool IsFirst>
ObjPtr GetPairElement(const std::vector<ObjPtr>& args, EnvPtr) {
    if (const auto cell = As<Cell>(args[0])) {
        if (cell->GetFirst() == nullptr) {
            throw RuntimeError("Empty pair");
        }
        if (IsFirst && cell->GetFirst() != nullptr) {
            return cell->GetFirst();
        }
        return cell->GetSecond();
    }
    throw RuntimeError("It is not pair");
}

ObjPtr MakeList(const std::vector<ObjPtr>& args, EnvPtr) {
    if (args.empty()) {
        return nullptr;
    }
    const auto ans = Heap::Make<Cell>(std::make_pair(args[0], std::nullopt));
    Cell* now = ans;
    for (size_t i = 1; i < args.size(); ++i) {
        now->UpdateSecond(Heap::Make<Cell>(std::make_pair(args[i], std::nullopt)));
        now = As<Cell>(now->GetSecond());
    }
    return ans;
}

template <bool IsRef>
ObjPtr GetRefElement(const std::vector<ObjPtr>& args, EnvPtr) {
    if (!Is<Cell>(args[0]) || !Is<Number>(args[1])) {
        throw RuntimeError("Cell list ref");
    }
    const Cell* now = As<Cell>(args[0]);
    const int need = As<Number>(args[1])->GetValue() - static_cast<int>(!IsRef);

    for (int i = 0; i < need; ++i) {
        if (!Is<Cell>(now->GetSecond())) {
            throw RuntimeError("To big ref");
        }
        now = As<Cell>(now->GetSecond());
    }
    if (now == nullptr) {
        throw RuntimeError("To big ref");
    }
    if (IsRef) {
        return now->GetFirst();
    }
    return now->GetSecond();
}

ObjPtr If(const std::vector<ObjPtr>& args, const EnvPtr env) {
    if (args.size() < 2 || args.size() > 3) {
        throw SyntaxError("bad if arguments");
    }
    if (const auto conditional = args[0]->CalculateValue(env);
        conditional == nullptr || *conditional) {
        return args[1]->CalculateValue(env);
    }
    if (args.size() < 3) {
        return nullptr;
    }
    return args[2]->CalculateValue(env);
}

ObjPtr IsSymbol(const std::vector<ObjPtr>& args, EnvPtr) {
    return Heap::Make<Bool>(Is<Symbol>(args[0]));
}

ObjPtr GetLambda(const std::vector<ObjPtr>& args, const EnvPtr env) {
    if (args.size() < 2) {
        throw SyntaxError("Not enough arguments for lambda");
    }

    const auto arguments_names_ptr = AstToVectorSerializer(args[0], env, false);
    size_t args_cnt = arguments_names_ptr.size();

    std::vector<Symbol*> arguments_names(args_cnt);

    for (size_t i = 0; i < args_cnt; ++i) {
        if (const auto argument_name = As<Symbol>(arguments_names_ptr[i])) {
            arguments_names[i] = argument_name;
            continue;
        }
        throw SyntaxError("No symbol in lambda arguments");
    }

    std::vector<ObjPtr> closure_deps{arguments_names_ptr};
    closure_deps.push_back(env);
    for (size_t i = 1; i < args.size(); ++i) {
        closure_deps.push_back(args[i]);
    }

    auto func = [env, args_cnt, arguments_names, args](const std::vector<ObjPtr>& func_args,
                                                       EnvPtr) -> ObjPtr {
        const auto func_env = Heap::Make<Environment>(env);

        for (size_t i = 0; i < args_cnt; ++i) {
            func_env->Define(arguments_names[i]->GetName(), func_args[i]);
        }
        auto res = args[1]->CalculateValue(func_env);
        for (size_t i = 2; i < args.size(); ++i) {
            res = args[i]->CalculateValue(func_env);
        }
        return res;
    };
    return Heap::Make<Function>(func, args_cnt, args_cnt, closure_deps);
}

ObjPtr DefineLambda(const std::vector<ObjPtr>& args, const EnvPtr env) {
    if (const auto first = As<Cell>(args[0]);
        const auto func_name = As<Symbol>(first->GetFirst())) {
        std::vector<ObjPtr> true_args = args;
        true_args[0] = first->GetSecond();
        env->Define(func_name->GetName(), GetLambda(true_args, env));
        return nullptr;
    }
    throw SyntaxError("Bad lambda define");
}

ObjPtr Define(const std::vector<ObjPtr>& args, const EnvPtr env) {
    if (args.size() != 2) {
        throw SyntaxError("bad define arguments");
    }
    if (Is<BadNullObject>(args[1])) {
        throw NameError("Bad assignable value");
    }
    const auto symb = As<Symbol>(args[0]);
    env->Define(symb->GetName(), args[1]);
    return nullptr;
}

ObjPtr Set(const std::vector<ObjPtr>& args, const EnvPtr env) {
    if (Is<BadNullObject>(args[1])) {
        throw NameError("Bad assignable value");
    }
    if (const auto symb = As<Symbol>(args[0])) {
        env->Set(symb->GetName(), args[1]);
        return nullptr;
    }
    throw SyntaxError("Setting not symbol");
}

template <bool is_first = true>
ObjPtr SetPair(const std::vector<ObjPtr>& args, const EnvPtr env) {
    if (Is<BadNullObject>(args[1])) {
        throw NameError("Bad assignable value");
    }

    Cell* mutable_pair;
    if (const auto symb = As<Symbol>(args[0])) {
        const auto mutable_pair_ptr = env->GetValue(symb->GetName());
        if (!mutable_pair_ptr.has_value() || !Is<Cell>(mutable_pair_ptr.value())) {
            throw RuntimeError("Ref not pair");
        }
        mutable_pair = As<Cell>(mutable_pair_ptr.value());
    } else if (Is<Cell>(args[0])) {
        mutable_pair = As<Cell>(args[0]);
    } else {
        throw SyntaxError("Setting not pair");
    }

    if (is_first) {
        mutable_pair->ChangeFirst(args[1]);
    } else {
        mutable_pair->ChangeSecond(args[1]);
    }

    return nullptr;
}

ObjPtr NameToObject(const std::string& name, const EnvPtr env) {
    if (const auto value = env->GetValue(name); value.has_value()) {
        return value.value();
    }
    throw NameError(name + " not found");
}

std::unordered_map<std::string, ObjPtr> GetGlobalScope() {
    return {
        {"quote", Heap::Make<Function>(Quote, 0, 1)},
        {"number?", Heap::Make<Function>(IsNumber, 1, 1)},
        {"=", Heap::Make<Function>(GetCmpLambda(std::equal_to<int>()))},
        {">", Heap::Make<Function>(GetCmpLambda(std::greater<int>()))},
        {"<", Heap::Make<Function>(GetCmpLambda(std::less<int>()))},
        {">=", Heap::Make<Function>(GetCmpLambda(std::greater_equal<int>()))},
        {"<=", Heap::Make<Function>(GetCmpLambda(std::less_equal<int>()))},
        {"+", Heap::Make<Function>(GetArithmeticLambda(0, std::plus<int>()))},
        {"-", Heap::Make<Function>(GetArithmeticLambda(std::nullopt, std::minus<int>()), 2)},
        {"*", Heap::Make<Function>(GetArithmeticLambda(1, std::multiplies<int>()))},
        {"/", Heap::Make<Function>(GetArithmeticLambda(std::nullopt, std::divides<int>()), 2)},
        {"max",
         Heap::Make<Function>(
             GetArithmeticLambda(std::nullopt, [](int a, int b) { return std::max(a, b); }), 1)},
        {"min",
         Heap::Make<Function>(
             GetArithmeticLambda(std::nullopt, [](int a, int b) { return std::min(a, b); }), 1)},
        {"abs", Heap::Make<Function>(Abs, 1, 1)},
        {"boolean?", Heap::Make<Function>(IsBoolean, 1, 1)},
        {"not", Heap::Make<Function>(Not, 1, 1)},
        {"and", Heap::Make<Function>(And)},
        {"or", Heap::Make<Function>(Or)},
        {"pair?", Heap::Make<Function>(IsPair, 1, 1)},
        {"null?", Heap::Make<Function>(IsNull, 1, 1)},
        {"list?", Heap::Make<Function>(IsList, 1, 1)},
        {"cons", Heap::Make<Function>(ConstructPair, 2, 2)},
        {"car", Heap::Make<Function>(GetPairElement<true>, 1, 1)},
        {"cdr", Heap::Make<Function>(GetPairElement<false>, 1, 1)},
        {"list", Heap::Make<Function>(MakeList)},
        {"list-ref", Heap::Make<Function>(GetRefElement<true>, 2, 2)},
        {"list-tail", Heap::Make<Function>(GetRefElement<false>, 2, 2)},
        {"if", Heap::Make<Function>(If)},
        {"symbol?", Heap::Make<Function>(IsSymbol)},
        {"define", Heap::Make<Function>(Define)},
        {"set!", Heap::Make<Function>(Set, 2, 2)},
        {"set-car!", Heap::Make<Function>(SetPair<true>, 2, 2)},
        {"set-cdr!", Heap::Make<Function>(SetPair<false>, 2, 2)},
        {"lambda", Heap::Make<Function>(GetLambda)},
        {"define_lambda", Heap::Make<Function>(DefineLambda)},
    };
}
}  // namespace helpers