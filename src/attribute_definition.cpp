#include "attribute_definition.h"
#include "godot_cpp/core/error_macros.hpp"
#include "godot_cpp/variant/variant.hpp"
#include "tag_manager.h"
#include "attribute_types.h"

using namespace godot;

void AttributeDefinition::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_attribute_tag"), &AttributeDefinition::get_attribute_tag);
    ClassDB::bind_method(D_METHOD("set_attribute_tag", "tag"), &AttributeDefinition::set_attribute_tag);
    ADD_PROPERTY(PropertyInfo(Variant::STRING_NAME, "attr_tag",
        PROPERTY_HINT_PLACEHOLDER_TEXT, "tag"),
        "set_attribute_tag", "get_attribute_tag");

    ClassDB::bind_method(D_METHOD("get_initial_value"), &AttributeDefinition::get_initial_value);
    ClassDB::bind_method(D_METHOD("set_initial_value", "value"), &AttributeDefinition::set_initial_value);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "initial_value"),
        "set_initial_value", "get_initial_value");

    ClassDB::bind_method(D_METHOD("get_constraint"), &AttributeDefinition::get_constraint);
    ClassDB::bind_method(D_METHOD("set_constraint", "constraint"), &AttributeDefinition::set_constraint);
    ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "constraint",
        PROPERTY_HINT_RESOURCE_TYPE, "AttributeConstraint"),
        "set_constraint", "get_constraint");
    
    ClassDB::bind_integer_constant(get_class_static(), "Operation", "ADD", Attribute::ADD);
    ClassDB::bind_integer_constant(get_class_static(), "Operation", "MULTIPLY", Attribute::MULTIPLY);
    ClassDB::bind_integer_constant(get_class_static(), "Operation", "OVERRIDE", Attribute::OVERRIDE);
}

StringName AttributeDefinition::get_attribute_tag() const { return attribute_tag; }

void AttributeDefinition::set_attribute_tag(const StringName& p_tag)
{
    TagManager* tag_manager = TagManager::get_singleton();
    ERR_FAIL_COND_MSG(!tag_manager, "AttributeDefinition: TagManager not available.");

    attribute_tag = p_tag;
}

float AttributeDefinition::get_initial_value() const { return initial_value; }

void AttributeDefinition::set_initial_value(float p_value) { initial_value = p_value; }

Ref<AttributeConstraint> AttributeDefinition::get_constraint() const { return constraint; }

void AttributeDefinition::set_constraint(const Ref<AttributeConstraint>& p_constraint) { constraint = p_constraint; }