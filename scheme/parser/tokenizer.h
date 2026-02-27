#pragma once

#include <variant>
#include <istream>
#include <string>

struct SymbolToken {
    explicit SymbolToken(int x);
    explicit SymbolToken(const std::string&);
    std::string name;

    bool operator==(const SymbolToken& other) const;
    SymbolToken& operator+=(char x);
};

struct QuoteToken {
    bool operator==(const QuoteToken&) const;
};

struct DotToken {
    bool operator==(const DotToken&) const;
};

enum class BracketToken { OPEN, CLOSE };

struct ConstantToken {
    ConstantToken() = default;
    explicit ConstantToken(int x);
    int value;

    bool operator==(const ConstantToken& other) const;
    ConstantToken& operator+=(int x);
};

using Token = std::variant<ConstantToken, BracketToken, SymbolToken, QuoteToken, DotToken>;

class Tokenizer {
public:
    explicit Tokenizer(std::istream* in);

    bool IsEnd() const;

    void Next();

    Token GetToken();

private:
    std::istream* in_;
    Token current_token_;
    bool is_end_{false};
};