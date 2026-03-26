#pragma once

#include "godot_cpp/core/binder_common.hpp"
#include <godot_cpp/classes/resource.hpp>
#include "attribute_constraint.h"

using namespace godot;

class AttributeDefinition : public Resource {
    GDCLASS(AttributeDefinition, Resource)

private:
    StringName attribute_tag;
    float initial_value = 0.0f;
    Ref<AttributeConstraint> constraint;

protected:
    static void _bind_methods();

public:
    AttributeDefinition() = default;

    StringName get_attribute_tag() const;
    void set_attribute_tag(const StringName& p_tag);

    float get_initial_value() const;
    void set_initial_value(float p_value);

    Ref<AttributeConstraint> get_constraint() const;
    void set_constraint(const Ref<AttributeConstraint>& p_constraint);
};