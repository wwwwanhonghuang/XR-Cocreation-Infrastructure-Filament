// registration.hpp
#pragma once
#include "ObjectFactory.hpp"

#define REGISTER_RENDER_OBJECT(KEY, TYPE) \
    namespace { \
        const bool g_registered_##TYPE = \
            ObjectFactory::instance().registerType( \
                KEY, [](){ return std::make_unique<TYPE>(); } \
            ); \
    }