#pragma once

#include "godot_cpp/core/binder_common.hpp"

using namespace godot;

namespace Attribute {
    enum Operation { 
        ADD, 
        MULTIPLY, 
        OVERRIDE 
    };
}

VARIANT_ENUM_CAST(Attribute::Operation)