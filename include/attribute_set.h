#pragma once

#include "godot_cpp/classes/resource.hpp"
#include "godot_cpp/classes/wrapped.hpp"
#include "godot_cpp/variant/typed_array.hpp"

using namespace godot;

class AttributeDefinition;

class AttributeSet : public Resource {
    GDCLASS(AttributeSet, Resource)

    TypedArray<AttributeDefinition> attributes;

protected:
    static void _bind_methods();

public:
    AttributeSet() = default;

    TypedArray<AttributeDefinition> get_attributes() const;
    void set_attributes(const TypedArray<AttributeDefinition>& p_attributes);

    int get_attribute_count() const { return attributes.size(); }
    
    Ref<AttributeDefinition> get_attribute_by_index(int index) const {
        ERR_FAIL_INDEX_V(index, attributes.size(), nullptr);
        return attributes[index];
    }
};