#pragma once

#include <string>

#include "object.h"

class Interpreter {
public:
    Interpreter();
    std::string Run(const std::string&);
    ~Interpreter();

private:
    Environment* env_;
};
