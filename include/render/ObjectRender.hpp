

// ObjectRender.hpp
#pragma once
#include <string>
#include <memory>
#include <yaml-cpp/yaml.h>

namespace filament { class Engine; class Scene; class Material; }

class RuntimeContext; // your ctx

class ObjectRender {
public:
    virtual ~ObjectRender() = default;

    // Called with YAML object node; parse fields like name/material/path/etc.
    virtual bool configure(const YAML::Node& node) = 0;

    // Create filament entities, add to scene, keep internal handles for destruction.
    virtual bool build(filament::Engine* engine,
                       filament::Scene* scene,
                       RuntimeContext* runtime) = 0;
    virtual void postBuild(filament::Engine* engine,
                           filament::Scene* scene,
                           RuntimeContext* runtime)
    {
        
    }
    virtual void tick(double dt,
                    filament::Engine* engine,
                    filament::Scene* scene,
                    RuntimeContext* runtime)
    {
        // default no-op
    }
    virtual const std::string& name() const = 0;
};