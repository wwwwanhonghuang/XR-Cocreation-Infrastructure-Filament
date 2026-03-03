// InfiniteFloorBuilder.hpp
#pragma once
#include <render/ObjectRender.hpp>
#include <string>

class InfiniteFloorBuilder : public ObjectRender {
public:
    bool configure(const YAML::Node& node) override;
    bool build(filament::Engine* engine,
               filament::Scene* scene,
               RuntimeContext* runtime) override;

    const std::string& name() const override { return mName; }

private:
    std::string mName;
    std::string mMaterialId;     // "lit"
    // store created entity / renderable pointer etc.
    // utils::Entity mEntity{};
};