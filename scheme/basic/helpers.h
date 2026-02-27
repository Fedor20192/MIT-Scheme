#pragma once

#include <vector>
#include <string>

#include "object.h"

namespace helpers {
std::vector<ObjPtr> AstToVectorSerializer(const ObjPtr&);

ObjPtr NameToObject(const std::string&);
}  // namespace helpers