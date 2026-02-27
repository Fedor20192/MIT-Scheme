#include "tokenizer.h"

SymbolToken::SymbolToken(const int x) {
    const char symb = static_cast<char>(x);
    name = std::string{symb};
}

SymbolToken::SymbolToken(const std::string& str) : name(str) {
}

SymbolToken& SymbolToken::operator+=(const char x) {
    name += x;
    return *this;
}

bool SymbolToken::operator==(const SymbolToken& other) const {
    return name == other.name;
}

bool QuoteToken::operator==(const QuoteToken&) const {
    return true;
}

bool DotToken::operator==(const DotToken&) const {
    return true;
}

ConstantToken::ConstantToken(const int x) {
    value = x;
}

bool ConstantToken::operator==(const ConstantToken& other) const {
    return value == other.value;
}

ConstantToken& ConstantToken::operator+=(const int x) {
    value = value * 10 + x;
    return *this;
}
