#include "scheme.h"
#include "tokenizer.h"
#include "parser.h"
#include "error.h"
#include "gc.h"
#include "helpers.h"

#include <sstream>

Interpreter::Interpreter() : env_(std::make_shared<Environment>(helpers::GetGlobalScope())) {
}

std::string Interpreter::Run(const std::string &input) {
    std::stringstream ss{input};
    auto tokenizer = Tokenizer(&ss);
    const ObjPtr beg = Read(&tokenizer);

    if (beg == nullptr) {
        throw SyntaxError("No first");
    }

    std::string result;
    if (const auto res = beg->CalculateValue(env_); res != nullptr) {
        result = res->Serialize();
    } else {
        result = "()";
    }
    GC::GetInstance().Clear();
    return result;
}

Interpreter::~Interpreter() {
    GC::GetInstance().Clear();
}
