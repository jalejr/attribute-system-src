#include "attribute_set.h"

#include "attribute_definition.h"

using namespace godot;

void AttributeSet::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_attributes"), &AttributeSet::get_attributes);
    ClassDB::bind_method(D_METHOD("set_attributes", "attributes"),
        &AttributeSet::set_attributes);
    
    ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "attributes", PROPERTY_HINT_TYPE_STRING,
        String::num(Variant::OBJECT) + "/" +
        String::num(PROPERTY_HINT_RESOURCE_TYPE) + ":AttributeDefinition"),
        "set_attributes", "get_attributes");
}

TypedArray<AttributeDefinition> AttributeSet::get_attributes() const { return attributes; }

void AttributeSet::set_attributes(const TypedArray<AttributeDefinition>& p_attributes) { attributes = p_attributes; }