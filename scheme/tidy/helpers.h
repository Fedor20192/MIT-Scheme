#pragma once

#include <vector>
#include <string>

#include "object.h"

namespace helpers {
std::vector<ObjPtr> AstToVectorSerializer(ObjPtr, EnvPtr, bool need_calculate = true);

ObjPtr NameToObject(const std::string&, EnvPtr);

std::unordered_map<std::string, ObjPtr> GetGlobalScope();
}  // namespace helpers