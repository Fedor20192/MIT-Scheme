#pragma once

#include <vector>
#include <memory>

class Object;
class Environment;

class GC {
public:
    std::shared_ptr<Object> Reg(const std::shared_ptr<Object>& obj);
    std::shared_ptr<Environment> Reg(const std::shared_ptr<Environment>& env);

    static GC& GetInstance() {
        static GC instance;
        return instance;
    }

    void Clear() const;

    GC(GC const&) = delete;
    GC& operator=(GC const&) = delete;
    GC(GC&&) = delete;
    GC& operator=(GC&&) = delete;

private:
    GC() = default;

    std::vector<std::weak_ptr<Object>> objects_{};
    std::vector<std::weak_ptr<Environment>> environments_{};
};
