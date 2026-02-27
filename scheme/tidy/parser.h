#pragma once

#include "object.h"
#include "tokenizer.h"

Object* Read(Tokenizer* tokenizer, bool is_quote = false);