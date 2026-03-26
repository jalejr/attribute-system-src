#pragma once

#include "godot_cpp/classes/wrapped.hpp"
#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/core/gdvirtual.gen.inc>
#include "attribute_system.h"

using namespace godot;

class AttributeDefinition;

class AttributeConstraint : public Resource {
    GDCLASS(AttributeConstraint, Resource)

protected:
    static void _bind_methods();

public:
    AttributeConstraint() = default;

    GDVIRTUAL3R(float, _constrain, StringName, float, AttributeSystem*)

    virtual float constrain(
        const StringName& p_attribute_tag,
        float p_new_value,
        AttributeSystem* p_attribute_system
    );
};