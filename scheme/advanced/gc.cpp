#include "gc.h"
#include "object.h"

std::shared_ptr<Object> GC::Reg(const std::shared_ptr<Object>& obj) {
    objects_.push_back(obj);
    return obj;
}

std::shared_ptr<Environment> GC::Reg(const std::shared_ptr<Environment>& env) {
    environments_.push_back(env);
    return env;
}

void GC::Clear() const {
    for (size_t i = 0; i < objects_.size(); ++i) {
        if (!objects_[i].expired()) {
            free(objects_[i].lock().get());
        }
    }
}
