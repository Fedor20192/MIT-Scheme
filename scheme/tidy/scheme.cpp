#include "scheme.h"
#include "tokenizer.h"
#include "parser.h"
#include "error.h"
#include "helpers.h"
#include "heap.h"

#include <sstream>

Interpreter::Interpreter() {
    env_ = Heap::Make<Environment>(helpers::GetGlobalScope());
    Heap::AddRoot(env_);
}

std::string Interpreter::Run(const std::string &input) {
    std::stringstream ss{input};
    auto tokenizer = Tokenizer(&ss);
    const ObjPtr beg = Read(&tokenizer);

    if (beg == nullptr) {
        throw SyntaxError("No first");
    }

    std::string result = "()";
    if (const auto res = beg->CalculateValue(env_); res != nullptr) {
        result = res->Serialize();
    }
    Heap::Clear();
    return result;
}

Interpreter::~Interpreter() {
    Heap::RemoveRoot(env_);
    Heap::Clear();
}
