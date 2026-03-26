#pragma once

#include "reactive_state.h"
#include <cstdint>
#include <optional>
#include <unordered_map>
#include "attribute_types.h"

using namespace godot;

class AttributeHandle;
class AttributeSystem;
class AttributeDefinition;

struct Modifier {
    Attribute::Operation operation = Attribute::ADD;
    float value = 0.0f;
};

struct AttributeInstance {
    const AttributeDefinition* definition = nullptr;
    Ref<AttributeHandle> handle = nullptr;

    float base = 0.0f;
    float add_sum = 0.0f;
    float multiply_product = 1.0f;

    std::unordered_map<uint64_t, Modifier> id_to_modifier;
    std::optional<Modifier> override_modifier;
    uint64_t override_id;

    float value = 0.0f;
    float prev_value = 0.0f;
    bool is_dirty = false;

    Ref<ReactiveState> constraint_state;

    void initialize(const AttributeDefinition* p_definition, Ref<AttributeHandle> p_handle);

    void push_modifier(uint64_t p_id, Attribute::Operation p_op, float p_value);
    void pop_modifier(uint64_t p_id);
    bool has_modifiers_for(uint64_t p_id) const;

    void mark_dirty();

    float get_current_value(AttributeSystem* p_attributes);
    float get_base_value() const;

    void propagate();
    void resolve(AttributeSystem* p_attributes);

private:
    float _compute(AttributeSystem* p_attributes) const;
};