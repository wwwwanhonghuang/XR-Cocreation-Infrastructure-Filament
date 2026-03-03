#pragma once
#include <filament/Material.h>
#include <context/RuntimeContext.hpp>
#include <memory>

filament::Material* getMaterial(RuntimeContext* runtime, const std::string& id);

