// OpenposeExampleBuilder.hpp
#pragma once
#include <render/ObjectRender.hpp>
#include <string>

class OpenposeExampleBuilder : public ObjectRender {
public:
    bool configure(const YAML::Node& node) override;
    bool build(filament::Engine* engine,
               filament::Scene* scene,
               RuntimeContext* runtime) override;

    const std::string& name() const override { return mName; }
    virtual void postBuild(filament::Engine* engine,
                           filament::Scene* scene,
                           RuntimeContext* runtime) override;
    void tick(double dt,
            filament::Engine* engine,
            filament::Scene* scene,
            RuntimeContext* runtime) override;
private:
    std::string mName;
    std::string mModelPath;
};