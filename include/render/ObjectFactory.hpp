// ObjectFactory.hpp
#pragma once
#include <string>
#include <unordered_map>
#include <functional>
#include <memory>
#include <render/ObjectRender.hpp>

class ObjectRender;

class ObjectFactory {
public:
    using Creator = std::function<std::unique_ptr<ObjectRender>()>;

    static ObjectFactory& instance() {
        static ObjectFactory inst;
        return inst;
    }

    bool registerType(const std::string& key, Creator c) {
        return creators.emplace(key, std::move(c)).second;
    }

    std::unique_ptr<ObjectRender> create(const std::string& key) const {
        auto it = creators.find(key);
        if (it == creators.end()) return nullptr;
        return (it->second)();
    }

private:
    std::unordered_map<std::string, Creator> creators;
};