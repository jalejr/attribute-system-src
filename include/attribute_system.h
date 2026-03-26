#pragma once

#include <godot_cpp/classes/node.hpp>
#include <unordered_map>
#include "attribute_handle.h"
#include "tag_manager.h"
#include "identity_hash.h"
#include "attribute_types.h"
#include "attribute_instance.h"

using namespace godot;

class EffectContext;
class AttributeSet;
class AttributeDefinition;

class AttributeSystem : public Node {
    GDCLASS(AttributeSystem, Node)

    TypedArray<AttributeSet> attribute_sets;

    std::vector<AttributeInstance> instances;
    std::unordered_map<uint32_t, uint32_t, IdentityHash> tag_idx_to_instance_idx;

    TagManager* tag_manager = nullptr;

protected:
    static void _bind_methods();
    void _notification(int p_what);

public:
    AttributeSystem() = default;

    void _ready() override;

    TypedArray<AttributeSet> get_attribute_sets() const;
    void set_attribute_sets(const TypedArray<AttributeSet>& p_attribute_sets);

    void add_attribute_set(const Ref<AttributeSet>& p_attribute_set);
    void remove_attribute_set(const Ref<AttributeSet>& p_attribute_set);

    float get_current_value(const StringName& p_attribute_tag);
    float get_base_value(const StringName& p_attribute_tag) const;

    void add(const StringName& p_attribute_tag, float p_value);
    void multiply(const StringName& p_attribute_tag, float p_value);
    void override(const StringName& p_attribute_tag, float p_value);

    void push_modifier(
        const StringName& p_attribute_tag, 
        int64_t p_key, 
        Attribute::Operation p_operation,
        float p_value
    );
    void pop_modifier(const StringName& p_attribute_tag, int64_t p_key);

    Ref<AttributeHandle> get_handle(const StringName& p_attribute_tag) const;
    TypedArray<StringName> get_registered_attribute_tags() const;

    void propagate();

    AttributeInstance* get_instance(const StringName& p_attribute_tag);

private:
    void _register_set(const Ref<AttributeSet>& p_attribute_set);
    void _register_instance(const AttributeDefinition* p_attribute_definition);

    void _init_constraint_for_instance(AttributeInstance& p_instance);
    void _init_constraint_for_instances();
    void _mark_instance_dirty(const StringName& p_tag);

    AttributeInstance* _get_attribute(const StringName& p_attribute_tag);
    const AttributeInstance* _get_attribute(const StringName& p_attribute_tag) const;
    uint32_t _get_attribute_tag_index(const StringName& p_attribute_tag) const;
};
