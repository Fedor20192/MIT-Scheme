#include "parser.h"
#include "error.h"

std::shared_ptr<Object> ReadList(Tokenizer* tokenizer);

std::shared_ptr<Object> Read(Tokenizer* tokenizer) {
    const Token token = tokenizer->GetToken();
    tokenizer->Next();
    if (const auto const_tok = std::get_if<ConstantToken>(&token)) {
        return std::make_shared<Number>(const_tok->value);
    } else if (const auto symb_tok = std::get_if<SymbolToken>(&token)) {
        return std::make_shared<Symbol>(symb_tok->name);
    } else if (const auto brace_tok = std::get_if<BracketToken>(&token)) {
        if (*brace_tok == BracketToken::OPEN) {
            return ReadList(tokenizer);
        }
        throw SyntaxError("Bad close");
    } else if (std::get_if<QuoteToken>(&token)) {
        throw SyntaxError("Quote not allowed");
    } else if (std::get_if<DotToken>(&token)) {
        throw SyntaxError("Bad dot");
    }

    return nullptr;
}

std::shared_ptr<Object> ReadList(Tokenizer* tokenizer) {
    auto ret_cell = std::make_shared<Cell>();
    auto now_cell = ret_cell;
    while (true) {
        const Token token = tokenizer->GetToken();

        if (std::get_if<DotToken>(&token)) {
            tokenizer->Next();
            now_cell->UpdateSecond(Read(tokenizer));
        } else if (std::get_if<QuoteToken>(&token)) {
            throw SyntaxError("Quote not allowed");
        } else if (std::get_if<BracketToken>(&token) &&
                   *std::get_if<BracketToken>(&token) == BracketToken::CLOSE) {
            tokenizer->Next();
            break;
        } else if (!now_cell->First().has_value()) {
            now_cell->UpdateFirst(Read(tokenizer));
        } else {
            now_cell->UpdateSecond(std::make_shared<Cell>());
            now_cell = std::static_pointer_cast<Cell>(now_cell->GetSecond());
            now_cell->UpdateFirst(Read(tokenizer));
        }
    }

    if (!ret_cell->First().has_value()) {
        return nullptr;
    }
    return ret_cell;
}
