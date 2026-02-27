#pragma once

#include <string>
#include <memory>

#include "object.h"

class Interpreter {
public:
    Interpreter();
    std::string Run(const std::string&);
    ~Interpreter();

private:
    std::shared_ptr<Environment> env_;
};
