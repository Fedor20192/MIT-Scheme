#include <cctype>

#include "tokenizer.h"
#include "error.h"

Tokenizer::Tokenizer(std::istream* in) : in_(in), current_token_(BracketToken()) {
    Next();
}

bool Tokenizer::IsEnd() const {
    return is_end_;
}

void Tokenizer::Next() {
    int symbol = ' ';
    while (in_->peek() != EOF && std::isspace(symbol)) {
        symbol = in_->get();
    }

    if (symbol == ' ') {
        is_end_ = true;
        return;
    }

    if (symbol == '(') {
        current_token_ = BracketToken::OPEN;
    } else if (symbol == ')') {
        current_token_ = BracketToken::CLOSE;
    } else if (symbol == '\'') {
        current_token_ = QuoteToken();
    } else if (symbol == '.') {
        current_token_ = DotToken();
    } else if (std::isdigit(symbol) ||
               ((symbol == '+' || symbol == '-') && std::isdigit(in_->peek()))) {
        bool is_negative{false};
        if (symbol == '+') {
            symbol = in_->get();
        } else if (symbol == '-') {
            is_negative = true;
            symbol = in_->get();
        }
        int digit = symbol - '0';
        current_token_ = ConstantToken(digit);

        while (in_->peek() != EOF) {
            symbol = in_->peek();
            if (!std::isdigit(symbol)) {
                break;
            }

            digit = symbol - '0';
            const auto x = std::get_if<ConstantToken>(&current_token_);
            *x += digit;

            in_->get();
        }
        if (is_negative) {
            const auto x = std::get_if<ConstantToken>(&current_token_);
            current_token_ = ConstantToken(-x->value);
        }
    } else {
        current_token_ = SymbolToken(symbol);
        while (in_->peek() != EOF) {
            symbol = in_->peek();
            if (std::isspace(symbol) || symbol == '(' || symbol == ')' || symbol == '\'' ||
                symbol == '.') {
                break;
            }

            const auto x = std::get_if<SymbolToken>(&current_token_);
            *x += symbol;
            in_->get();
        }
    }
}

Token Tokenizer::GetToken() {
    if (IsEnd()) {
        throw SyntaxError("EOF");
    }
    return current_token_;
}
