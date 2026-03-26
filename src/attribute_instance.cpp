#include "attribute_instance.h"

#include "attribute_handle.h"
#include "dependency_tracker.h"
#include "attribute_constraint.h"
#include "attribute_definition.h"


void AttributeInstance::initialize(const AttributeDefinition* p_definition, Ref<AttributeHandle> p_handle)
{
    definition = p_definition;
    handle = p_handle;
    base = p_definition->get_initial_value();
    value = base;
    prev_value = base;
    multiply_product = 1.0f;
}

void AttributeInstance::push_modifier(uint64_t p_id, Attribute::Operation p_op, float p_value)
{
    switch (p_op) {
        case Attribute::ADD:
            id_to_modifier[p_id] = { p_op, p_value };
            add_sum += p_value;
            break;
        case Attribute::MULTIPLY:
            ERR_FAIL_COND_MSG(p_value == 0.0f,
                    "AttributeInstance: MULTIPLY with 0.0 is not permitted for modifiers.");
            id_to_modifier[p_id] = { p_op, p_value };
            multiply_product *= p_value;
            break;
        case Attribute::OVERRIDE:
            ERR_FAIL_COND_MSG(override_modifier.has_value(),
                    "AttributeInstance: a second OVERRIDE was rejected — "
                    "remove the existing OVERRIDE before adding another.");
            override_modifier = { p_op, p_value };
            override_id = p_id;
            break;  
    }

    mark_dirty();
}

void AttributeInstance::pop_modifier(uint64_t p_id)
{
    if (override_modifier.has_value() && override_id == p_id) {
        override_modifier.reset();
        override_id = 0;
        mark_dirty();
        return;
    }

    auto it = id_to_modifier.find(p_id);
    if (it == id_to_modifier.end()) return;

    const Modifier& modifier = it->second;

    switch(modifier.operation) {
        case Attribute::ADD:
            add_sum -= modifier.value;
            id_to_modifier.erase(it);
            break;
        case Attribute::MULTIPLY: {
            float mod_value = modifier.value;
            id_to_modifier.erase(it);

            bool has_remaining_mult = false;
            for (const auto& [_, mod] : id_to_modifier) {
                if (mod.operation == Attribute::MULTIPLY) {
                    has_remaining_mult = true;
                    break;
                }
            }

            // This is to try and fix float innacurracy
            multiply_product = has_remaining_mult ? multiply_product / mod_value : 1.0f;
            break;
        }
        default: break;
    }

    mark_dirty();
}

bool AttributeInstance::has_modifiers_for(uint64_t p_id) const
{
    if (override_modifier.has_value() && override_id == p_id) return true;
    return id_to_modifier.find(p_id) != id_to_modifier.end();
}

void AttributeInstance::mark_dirty()
{
    is_dirty = true;
    if (handle.is_valid()) handle->emit_value_dirtied();
}

float AttributeInstance::get_current_value(AttributeSystem* p_attributes)
{
    DependencyTracker::get().record(this);
    if (is_dirty) {
        resolve(p_attributes);
    }

    return value;
}

float AttributeInstance::get_base_value() const
{
    return base;
}

float AttributeInstance::_compute(AttributeSystem* p_attributes) const
{
    float result;
    
    if (override_modifier.has_value()) {
        result = override_modifier->value;
    } else {
        result = (base + add_sum) * multiply_product;
    }

    if (p_attributes && definition->get_constraint().is_valid()) {
        result = definition->get_constraint()->constrain(
            definition->get_attribute_tag(), 
            result, 
            p_attributes
        );
    }

    return result;
}

void AttributeInstance::propagate()
{
    if (value != prev_value && handle.is_valid()) {
        handle->emit_value_changed(prev_value, value);
        prev_value = value;
    }

    is_dirty = false;
}

void AttributeInstance::resolve(AttributeSystem* p_attributes)
{
    float pre_constraint = (base + add_sum) * multiply_product;
    value = _compute(p_attributes);

    if (value != pre_constraint) {
        base = value / multiply_product - add_sum;
    }

    is_dirty = false;
}