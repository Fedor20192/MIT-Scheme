#pragma once

#include <vector>
#include <string>

#include "object.h"

namespace helpers {
std::vector<ObjPtr> AstToVectorSerializer(const ObjPtr&, const EnvPtr&, bool need_calculate = true);

ObjPtr NameToObject(const std::string&, const EnvPtr&);

std::unordered_map<std::string, ObjPtr> GetGlobalScope();
}  // namespace helpers