#include "parser.h"
#include "error.h"
#include "heap.h"

ObjPtr ReadList(Tokenizer* tokenizer, bool is_quote);

ObjPtr Read(Tokenizer* tokenizer, const bool is_quote) {
    const Token token = tokenizer->GetToken();
    tokenizer->Next();
    if (const auto const_tok = std::get_if<ConstantToken>(&token)) {
        return Heap::Make<Number>(const_tok->value);
    } else if (const auto symb_tok = std::get_if<SymbolToken>(&token)) {
        if (symb_tok->name.size() == 2 && symb_tok->name[0] == '#') {
            return Heap::Make<Bool>(symb_tok->name);
        }
        return Heap::Make<Symbol>(symb_tok->name);
    } else if (const auto brace_tok = std::get_if<BracketToken>(&token)) {
        if (*brace_tok == BracketToken::OPEN) {
            return ReadList(tokenizer, is_quote);
        }
        throw SyntaxError("Bad close");
    } else if (std::get_if<QuoteToken>(&token)) {
        const auto ret = Heap::Make<Cell>();
        ret->UpdateFirst(Heap::Make<Symbol>("quote"));
        ret->UpdateSecond(Heap::Make<Cell>());
        const auto next = static_cast<Cell*>(ret->GetSecond());
        next->UpdateFirst(Read(tokenizer, true));
        return ret;
    } else if (std::get_if<DotToken>(&token)) {
        throw SyntaxError("Bad dot");
    }

    return nullptr;
}

ObjPtr ReadList(Tokenizer* tokenizer, const bool is_quote) {
    const auto ret_cell = Heap::Make<Cell>();
    auto now_cell = ret_cell;
    while (true) {
        const Token token = tokenizer->GetToken();

        if (std::get_if<DotToken>(&token)) {
            tokenizer->Next();
            now_cell->UpdateSecond(Read(tokenizer, is_quote));
        } else if (std::get_if<QuoteToken>(&token)) {
            tokenizer->Next();
            const auto quote_cell = Heap::Make<Cell>();
            quote_cell->UpdateFirst(Heap::Make<Symbol>("quote"));
            quote_cell->UpdateSecond(Heap::Make<Cell>());

            const auto quote_second = static_cast<Cell*>(quote_cell->GetSecond());
            quote_second->UpdateFirst(Read(tokenizer, true));

            if (!now_cell->First().has_value()) {
                now_cell->UpdateFirst(quote_cell);
            } else {
                now_cell->UpdateSecond(Heap::Make<Cell>());
                now_cell = static_cast<Cell*>(now_cell->GetSecond());
                now_cell->UpdateFirst(quote_cell);
            }
        } else if (const auto br_tok = std::get_if<BracketToken>(&token);
                   br_tok != nullptr && *br_tok == BracketToken::CLOSE) {
            tokenizer->Next();
            break;
        } else if (!now_cell->First().has_value()) {
            now_cell->UpdateFirst(Read(tokenizer, is_quote));
        } else {
            now_cell->UpdateSecond(Heap::Make<Cell>());
            now_cell = static_cast<Cell*>(now_cell->GetSecond());
            now_cell->UpdateFirst(Read(tokenizer, is_quote));
        }
    }

    if (!ret_cell->First().has_value() && !is_quote) {
        return nullptr;
    }
    return ret_cell;
}
