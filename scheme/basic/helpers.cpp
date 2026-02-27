#include "helpers.h"
#include "error.h"

#include <optional>

namespace helpers {
std::vector<ObjPtr> AstToVectorSerializer(const ObjPtr& obj) {
    std::vector<ObjPtr> result;
    ObjPtr now = obj;

    while (const auto now_cell = As<Cell>(now)) {
        if (now_cell->GetFirst() == nullptr) {
            throw RuntimeError("Empty cell");
        }

        try {
            result.push_back(now_cell->GetFirst()->CalculateValue());
        } catch (RuntimeError&) {
            auto func = [](const std::vector<ObjPtr>&) -> ObjPtr {
                throw RuntimeError("Bad function");
            };
            result.push_back(std::make_shared<Function>(func));
        }
        now = now_cell->GetSecond();
    }

    if (now != nullptr) {
        result.push_back(now->CalculateValue());
    }
    return result;
}

template <typename CompareFunction>
std::function<ObjPtr(std::vector<ObjPtr>)> GetCmpLambda(CompareFunction cmp) {
    return [=](const std::vector<ObjPtr>& args) {
        for (size_t i = 0; i < args.size(); ++i) {
            if (!Is<Number>(args[i])) {
                throw RuntimeError("No int in compare");
            }
            if (i == 0) {
                continue;
            }
            const auto prev = As<Number>(args[i - 1]);
            const auto now = As<Number>(args[i]);
            if (!cmp(prev->GetValue(), now->GetValue())) {
                return std::make_shared<Bool>(false);
            }
        }
        return std::make_shared<Bool>(true);
    };
}

template <typename ArithmeticFunction>
std::function<ObjPtr(std::vector<ObjPtr>)> GetArithmeticLambda(
    const std::optional<int> default_value, ArithmeticFunction func) {
    return [=](const std::vector<ObjPtr>& args) {
        if (args.empty()) {
            if (default_value.has_value()) {
                return std::make_shared<Number>(default_value.value());
            }
            throw RuntimeError("No default args");
        }

        std::shared_ptr<Number> res;
        for (size_t i = 0; i < args.size(); ++i) {
            if (!Is<Number>(args[i])) {
                throw RuntimeError("No int in arithmetic");
            }
            if (i == 0) {
                res = As<Number>(args[0]);
                continue;
            }
            const auto now = As<Number>(args[i]);
            res = std::make_shared<Number>(func(res->GetValue(), now->GetValue()));
        }
        return res;
    };
}

ObjPtr IsList(const ObjPtr& arg) {
    if (arg == nullptr) {
        return std::make_shared<Bool>(true);
    }

    if (!Is<Cell>(arg)) {
        return std::make_shared<Bool>(false);
    }

    const auto cell = As<Cell>(arg);

    if (cell->GetFirst() == nullptr && cell->GetSecond() == nullptr) {
        return std::make_shared<Bool>(true);
    }
    return std::make_shared<Bool>(As<Bool>(IsList(cell->GetSecond()))->GetValue());
}

ObjPtr And(const std::vector<ObjPtr>& args) {
    if (args.empty()) {
        return std::make_shared<Bool>(true);
    }
    for (size_t i = 0; i < args.size(); ++i) {
        bool now{true};
        if (const auto val = As<Bool>(args[i])) {
            now = val->GetValue();
        }
        if (!now) {
            return std::make_shared<Bool>(false);
        }
    }
    return args.back();
}

ObjPtr Or(const std::vector<ObjPtr>& args) {
    if (args.empty()) {
        return std::make_shared<Bool>(false);
    }
    for (size_t i = 0; i < args.size(); ++i) {
        bool now{false};
        if (const auto val = As<Bool>(args[i])) {
            now = val->GetValue();
        }
        if (now || !Is<Bool>(args[i])) {
            return args[i];
        }
    }
    return args.back();
}

template <bool IsFirst>
ObjPtr GetPairElement(const std::vector<ObjPtr>& args) {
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

ObjPtr MakeList(const std::vector<ObjPtr> &args) {
    if (args.empty()) {
        return ObjPtr(nullptr);
    }
    const auto ans = std::make_shared<Cell>(std::make_pair(args[0], std::nullopt));
    std::shared_ptr<Cell> now = ans;
    for (size_t i = 1; i < args.size(); ++i) {
        now->UpdateSecond(std::make_shared<Cell>(std::make_pair(args[i], std::nullopt)));
        now = As<Cell>(now->GetSecond());
    }
    return ans;
}

template <bool IsRef>
ObjPtr GetRefElement(const std::vector<ObjPtr>& args) {
    if (!Is<Cell>(args[0]) || !Is<Number>(args[1])) {
        throw RuntimeError("Cell list ref");
    }
    std::shared_ptr<Cell> now = As<Cell>(args[0]);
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

ObjPtr If(const std::vector<ObjPtr>& args) {
    if (args.size() < 2 || args.size() > 3) {
        throw SyntaxError("bad if arguments");
    }
    if (const auto boolean = As<Bool>(args[0])) {
        if (boolean->GetValue()) {
            return args[1];
        }
        if (args.size() == 3) {
            return args[2];
        }
        return std::shared_ptr<Object>(nullptr);
    }
    return args[1];
}

ObjPtr NameToObject(const std::string& name) {
    if (name == "quote") {
        auto func = [](const std::vector<ObjPtr>& args) -> ObjPtr {
            if (args.empty() || args[0] == nullptr) {
                return std::make_shared<Cell>(std::make_pair(nullptr, nullptr));
            }
            return args[0];
        };
        return std::make_shared<Function>(func, 0, 1);
    } else if (name == "number?") {
        auto func = [](const std::vector<ObjPtr>& args) -> ObjPtr {
            return std::make_shared<Bool>(Is<Number>(args[0]));
        };
        return std::make_shared<Function>(func, 1, 1);
    } else if (name == "=") {
        return std::make_shared<Function>(GetCmpLambda(std::equal_to<int>()));
    } else if (name == ">") {
        return std::make_shared<Function>(GetCmpLambda(std::greater<int>()));
    } else if (name == "<") {
        return std::make_shared<Function>(GetCmpLambda(std::less<int>()));
    } else if (name == ">=") {
        return std::make_shared<Function>(GetCmpLambda(std::greater_equal<int>()));
    } else if (name == "<=") {
        return std::make_shared<Function>(GetCmpLambda(std::less_equal<int>()));
    } else if (name == "+") {
        return std::make_shared<Function>(GetArithmeticLambda(0, std::plus<int>()));
    } else if (name == "-") {
        return std::make_shared<Function>(GetArithmeticLambda(std::nullopt, std::minus<int>()), 2);
    } else if (name == "*") {
        return std::make_shared<Function>(GetArithmeticLambda(1, std::multiplies<int>()));
    } else if (name == "/") {
        return std::make_shared<Function>(GetArithmeticLambda(std::nullopt, std::divides<int>()),
                                          2);
    } else if (name == "max") {
        auto max = [](const int a, const int b) { return std::max(a, b); };
        return std::make_shared<Function>(GetArithmeticLambda(std::nullopt, max), 1);
    } else if (name == "min") {
        auto min = [](const int a, const int b) { return std::min(a, b); };
        return std::make_shared<Function>(GetArithmeticLambda(std::nullopt, min), 1);
    } else if (name == "abs") {
        auto func = [](const std::vector<ObjPtr>& args) -> ObjPtr {
            if (const auto val = As<Number>(args[0])) {
                return std::make_shared<Number>(std::abs(val->GetValue()));
            }
            throw RuntimeError("No int in abs");
        };
        return std::make_shared<Function>(func, 1, 1);
    } else if (name == "boolean?") {
        auto func = [](const std::vector<ObjPtr>& args) -> ObjPtr {
            return std::make_shared<Bool>(Is<Bool>(args[0]));
        };
        return std::make_shared<Function>(func, 1, 1);
    } else if (name == "not") {
        auto func = [](const std::vector<ObjPtr>& args) -> ObjPtr {
            if (const auto bo = As<Bool>(args[0])) {
                return std::make_shared<Bool>(!bo->GetValue());
            }
            return std::make_shared<Bool>(false);
        };
        return std::make_shared<Function>(func, 1, 1);
    } else if (name == "and") {
        return std::make_shared<Function>(And);
    } else if (name == "or") {
        return std::make_shared<Function>(Or);
    } else if (name == "pair?") {
        auto func = [](const std::vector<ObjPtr>& args) -> ObjPtr {
            ObjPtr ans = std::make_shared<Bool>(false);
            if (const auto val = As<Cell>(args[0])) {
                ans = std::make_shared<Bool>(val->GetFirst() != nullptr &&
                                             val->GetSecond() != nullptr);
            }
            return ans;
        };
        return std::make_shared<Function>(func, 1, 1);
    } else if (name == "null?") {
        auto func = [](const std::vector<ObjPtr>& args) -> ObjPtr {
            ObjPtr ans = std::make_shared<Bool>(false);
            if (const auto val = As<Cell>(args[0])) {
                ans = std::make_shared<Bool>(val->GetFirst() == nullptr ||
                                             val->GetSecond() == nullptr);
            }
            return ans;
        };
        return std::make_shared<Function>(func, 1, 1);
    } else if (name == "list?") {
        auto func = [](const std::vector<ObjPtr>& args) -> ObjPtr {
            return As<Bool>(IsList(args[0]));
        };
        return std::make_shared<Function>(func, 1, 1);
    } else if (name == "cons") {
        auto func = [](const std::vector<ObjPtr>& args) -> ObjPtr {
            return std::make_shared<Cell>(std::make_pair(args[0], args[1]));
        };
        return std::make_shared<Function>(func, 2, 2);
    } else if (name == "car") {
        return std::make_shared<Function>(GetPairElement<true>, 1, 1);
    } else if (name == "cdr") {
        return std::make_shared<Function>(GetPairElement<false>, 1, 1);
    } else if (name == "list") {
        return std::make_shared<Function>(MakeList);
    } else if (name == "list-ref") {
        return std::make_shared<Function>(GetRefElement<true>, 2, 2);
    } else if (name == "list-tail") {
        return std::make_shared<Function>(GetRefElement<false>, 2, 2);
    } else if (name == "if") {
        return std::make_shared<Function>(If);
    }
    return std::make_shared<Symbol>(name);
}
}  // namespace helpers