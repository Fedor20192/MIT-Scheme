#include "scheme.h"
#include "tokenizer.h"
#include "parser.h"
#include "error.h"

#include <sstream>

std::string Interpreter::Run(const std::string &input) {
    std::stringstream ss{input};
    auto tokenizer = Tokenizer(&ss);
    const ObjPtr beg = Read(&tokenizer);

    if (beg == nullptr) {
        throw SyntaxError("No first");
    }

    const auto res = beg->CalculateValue();

    std::string ans;
    if (res != nullptr) {
        ans = res->Serialize();
    } else {
        ans = "()";
    }
    return ans;
}
