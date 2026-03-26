#include "attribute_system.h"

#include "attribute_instance.h"
#include "attribute_definition.h"
#include "attribute_handle.h"
#include "dependency_tracker.h"
#include "attribute_set.h"
#include "godot_cpp/classes/engine.hpp"
#include "godot_cpp/core/error_macros.hpp"
#include "reactive_state.h"
#include "tag_manager.h"

void AttributeSystem::_bind_methods()
{
    ClassDB::bind_method(D_METHOD("get_attribute_sets"),
        &AttributeSystem::get_attribute_sets);
    ClassDB::bind_method(D_METHOD("set_attribute_sets", "attribute_sets"),
        &AttributeSystem::set_attribute_sets);
    
    ClassDB::bind_method(D_METHOD("get_current_value", "attribute_tag"), &AttributeSystem::get_current_value);
    ClassDB::bind_method(D_METHOD("get_base_value", "attribute_tag"), &AttributeSystem::get_base_value);
    ClassDB::bind_method(D_METHOD("add", "attribute_tag", "value"),  &AttributeSystem::add);
    ClassDB::bind_method(D_METHOD("multiply", "attribute_tag", "value"),  &AttributeSystem::multiply);
    ClassDB::bind_method(D_METHOD("override", "attribute_tag", "value"),  &AttributeSystem::override);
    ClassDB::bind_method(D_METHOD("get_handle", "attribute_tag"), &AttributeSystem::get_handle);
    ClassDB::bind_method(D_METHOD("get_registered_attribute_tags"),          &AttributeSystem::get_registered_attribute_tags);
    ClassDB::bind_method(D_METHOD("add_attribute_set", "attribute_set"),   &AttributeSystem::add_attribute_set);
    ClassDB::bind_method(D_METHOD("remove_attribute_set", "attribute_set"),   &AttributeSystem::remove_attribute_set);
    ClassDB::bind_method(D_METHOD("push_modifier", "attribute_tag", "key", "operation", "value"),
        &AttributeSystem::push_modifier);
    ClassDB::bind_method(D_METHOD("pop_modifier", "attribute_tag", "key"),
        &AttributeSystem::pop_modifier);
    ClassDB::bind_method(D_METHOD("propagate"), &AttributeSystem::propagate);
    ClassDB::bind_method(D_METHOD("_mark_instance_dirty", "tag"),
    &AttributeSystem::_mark_instance_dirty);

    ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "attribute_sets",
        PROPERTY_HINT_TYPE_STRING,
        String::num(Variant::OBJECT) + "/" +
        String::num(PROPERTY_HINT_RESOURCE_TYPE) + ":AttributeSet"),
        "set_attribute_sets", "get_attribute_sets");

    ADD_SIGNAL(MethodInfo("attribute_set_added",
        PropertyInfo(Variant::OBJECT, "attribute_set", PROPERTY_HINT_RESOURCE_TYPE, "AttributeSet")));
    ADD_SIGNAL(MethodInfo("attribute_set_removed",
        PropertyInfo(Variant::OBJECT, "attribute_set", PROPERTY_HINT_RESOURCE_TYPE, "AttributeSet")));
}

void AttributeSystem::_notification(int p_what) { 
    if (p_what == NOTIFICATION_PHYSICS_PROCESS) propagate();
}

void AttributeSystem::_ready() {
    tag_manager = TagManager::get_singleton();
    ERR_FAIL_COND_MSG(!tag_manager, "AttributeSystem: TagManager not available.");

    for (int i = 0; i < attribute_sets.size(); i++) {
        Ref<AttributeSet> attribute_set = attribute_sets[i];
        ERR_CONTINUE_MSG(
            attribute_set.is_null(), 
            "AttributeSystem: null AttributeSet skipped."
        );

        _register_set(attribute_set);
        emit_signal("attribute_set_added", attribute_set);
    }

    _init_constraint_for_instances();
    
    set_physics_process(true);
}

TypedArray<AttributeSet> AttributeSystem::get_attribute_sets() const { return attribute_sets; }

void AttributeSystem::set_attribute_sets(const TypedArray<AttributeSet>& p_attribute_sets) {
    attribute_sets = p_attribute_sets;
}

void AttributeSystem::add_attribute_set(const Ref<AttributeSet>& p_attribute_set)
{
    ERR_FAIL_COND_MSG(p_attribute_set.is_null(),
        "AttributeSystem::add_attribute_set: p_attribute_set is null.");

    _register_set(p_attribute_set);

    for (int i = 0; i < p_attribute_set->get_attribute_count(); i++) {
        Ref<AttributeDefinition> definition = p_attribute_set->get_attribute_by_index(i);

        if (definition.is_null()) continue;

        AttributeInstance* instance = _get_attribute(definition->get_attribute_tag());

        if (instance && !instance->constraint_state.is_valid()) _init_constraint_for_instance(*instance);
    }

    attribute_sets.push_back(p_attribute_set);

    emit_signal("attribute_set_added", p_attribute_set);
}

void AttributeSystem::remove_attribute_set(const Ref<AttributeSet>& p_attribute_set)
{
    ERR_FAIL_COND_MSG(p_attribute_set.is_null(),
        "AttributeSystem::remove_attribute_set: set_def is null.");
    
    for (int i = 0; i < p_attribute_set->get_attribute_count(); i++) {
        Ref<AttributeDefinition> attribute_definition = p_attribute_set->get_attribute_by_index(i);
        if (attribute_definition.is_null()) continue;

        uint32_t idx = tag_manager->get_tag_index(attribute_definition->get_attribute_tag());
        if (idx == TagManager::INVALID_INDEX) continue;

        auto instance_idx_it = tag_idx_to_instance_idx.find(idx);
        if (instance_idx_it == tag_idx_to_instance_idx.end()) continue;

        uint32_t instance_idx = instance_idx_it->second;

        if (instances[instance_idx].constraint_state.is_valid()) {
            instances[instance_idx].constraint_state->disconnect();
        }

        uint32_t last = static_cast<uint32_t>(instances.size() - 1);

        if (instance_idx != last) {
            // Swap the last instance into this slot and update its mapping.
            uint32_t displaced_idx = tag_manager->get_tag_index(
                instances[last].definition->get_attribute_tag());
            instances[instance_idx] = std::move(instances[last]);
            tag_idx_to_instance_idx[displaced_idx] = instance_idx;
        }

        instances.pop_back();
        tag_idx_to_instance_idx.erase(instance_idx_it);
    }

    for (int i = 0; i < attribute_sets.size(); i++) {
        if (attribute_sets[i] == p_attribute_set) {
            attribute_sets.remove_at(i);
            break;
        }
    }
    
    emit_signal("attribute_set_removed", p_attribute_set);
}

float AttributeSystem::get_current_value(const StringName& p_attribute_tag)
{
    AttributeInstance* instance = _get_attribute(p_attribute_tag);
    return instance ? instance->get_current_value(this) : 0.0f;
}

float AttributeSystem::get_base_value(const StringName& p_attribute_tag) const
{
    const AttributeInstance* instance = _get_attribute(p_attribute_tag);
    return instance ? instance->get_base_value() : 0.0f;
}

void AttributeSystem::add(const StringName& p_attribute_tag, float p_value)
{
    AttributeInstance* instance = _get_attribute(p_attribute_tag);

    if (!instance) return;

    instance->base += p_value;
    instance->mark_dirty();
}

void AttributeSystem::multiply(const StringName& p_attribute_tag, float p_value)
{
    AttributeInstance* instance = _get_attribute(p_attribute_tag);

    if (!instance) return;
    
    instance->base *= p_value;
    instance->mark_dirty();
}

void AttributeSystem::override(const StringName& p_attribute_tag, float p_value)
{
    AttributeInstance* instance = _get_attribute(p_attribute_tag);

    if (!instance) return;

    instance->base = p_value / instance->multiply_product - instance->add_sum;

    instance->mark_dirty();
}

void AttributeSystem::push_modifier(const StringName& p_attribute_tag, 
        int64_t p_key, 
        Attribute::Operation p_operation,
        float p_value)
{
    AttributeInstance* instance = _get_attribute(p_attribute_tag);

    ERR_FAIL_COND_MSG(!instance,
        vformat("AttributeSystem::push_modifier: attr_tag '%s' not found.",
            String(p_attribute_tag)));
    
    ERR_FAIL_COND_MSG(p_operation < 0 || p_operation > 2,
        "AttributeSystem::push_modifier: operation must be 0 (ADD), 1 (MULTIPLY), or 2 (OVERRIDE).");
    
    instance->push_modifier(static_cast<uint64_t>(p_key), p_operation, p_value);
}

void AttributeSystem::pop_modifier(const StringName& p_attribute_tag, int64_t p_key)
{
    AttributeInstance* inst = _get_attribute(p_attribute_tag);

    ERR_FAIL_COND_MSG(!inst,
        vformat(
            "AttributeSystem::pop_modifier: attr_tag '%s' not found.",
            String(p_attribute_tag)
        )
    );
    
    inst->pop_modifier(static_cast<uint64_t>(p_key));
}

Ref<AttributeHandle> AttributeSystem::get_handle(const StringName& p_attribute_tag) const
{
    const AttributeInstance* instance = _get_attribute(p_attribute_tag);
    return instance ? instance->handle : nullptr;
}

TypedArray<StringName> AttributeSystem::get_registered_attribute_tags() const
{
    TypedArray<StringName> result;
    result.resize(static_cast<int64_t>(instances.size()));

    for (int i = 0; i < (int64_t)instances.size(); i++) {
        result[i] = instances[i].definition->get_attribute_tag();
    }

    return result;
}

void AttributeSystem::propagate()
{
    for (AttributeInstance& instance : instances) {
        if (instance.is_dirty) instance.resolve(this);
    }

    for (AttributeInstance& instance : instances) {
        instance.propagate();
    }
}

AttributeInstance* AttributeSystem::get_instance(const StringName& p_attribute_tag)
{
    return _get_attribute(p_attribute_tag);
}

void AttributeSystem::_register_set(const Ref<AttributeSet>& p_attribute_set) {
    for (int i = 0; i < p_attribute_set->get_attribute_count(); i++) {
        _register_instance(p_attribute_set->get_attribute_by_index(i).ptr());
    }
}

void AttributeSystem::_register_instance(const AttributeDefinition* p_attribute_definition) {
    ERR_FAIL_COND_MSG(!p_attribute_definition, "AttributeSystem: null AttributeDefinition skipped.");

    uint32_t tag_idx = tag_manager->get_tag_index(p_attribute_definition->get_attribute_tag());

    if (!Engine::get_singleton()->is_editor_hint()) {
        ERR_FAIL_COND_MSG(
            tag_idx == TagManager::INVALID_INDEX,
            vformat(
                "AttributeSystem: attr_tag '%s' not registered in TagManager — skipped.",
                String(p_attribute_definition->get_attribute_tag())
            )
        );
    }


    if (tag_idx_to_instance_idx.find(tag_idx) != tag_idx_to_instance_idx.end()) return;

    Ref<AttributeHandle> handle;
    handle.instantiate();

    uint32_t instance_idx = static_cast<uint32_t>(instances.size());
    tag_idx_to_instance_idx[tag_idx] = instance_idx;
    instances.emplace_back();
    instances.back().initialize(p_attribute_definition, handle);
}

void AttributeSystem::_init_constraint_for_instance(AttributeInstance& p_instance)
{
    if (!p_instance.definition->get_constraint().is_valid()) return;

    Ref<ReactiveState> state;
    state.instantiate();
    state->set_callable(
        callable_mp(this, &AttributeSystem::_mark_instance_dirty)
            .bind(p_instance.definition->get_attribute_tag()));

    {
        TrackerScope scope(state.ptr(), &p_instance);
        p_instance.resolve(this);
    }

    if (state->has_dependencies()) {
        state->connect();
        p_instance.constraint_state = state;
    }
}

void AttributeSystem::_init_constraint_for_instances()
{
    for (AttributeInstance& instance : instances) {
        _init_constraint_for_instance(instance);
    }
}

void AttributeSystem::_mark_instance_dirty(const StringName& p_tag)
{
    AttributeInstance* instance = _get_attribute(p_tag);
    if (instance) instance->mark_dirty();
}

AttributeInstance* AttributeSystem::_get_attribute(const StringName& p_attribute_tag)
{
    uint32_t tag_idx = _get_attribute_tag_index(p_attribute_tag);

    if (tag_idx == TagManager::INVALID_INDEX) return nullptr;

    auto it = tag_idx_to_instance_idx.find(tag_idx);

    if (it == tag_idx_to_instance_idx.end()) return nullptr;

    return &instances[it->second];
}

const AttributeInstance* AttributeSystem::_get_attribute(const StringName& p_attribute_tag) const
{
    uint32_t tag_idx = _get_attribute_tag_index(p_attribute_tag);

    if (tag_idx == TagManager::INVALID_INDEX) return nullptr;

    auto it = tag_idx_to_instance_idx.find(tag_idx);

    if (it == tag_idx_to_instance_idx.end()) return nullptr;

    return &instances[it->second];
}

uint32_t AttributeSystem::_get_attribute_tag_index(const StringName& p_attribute_tag) const
{
    return tag_manager->get_tag_index(p_attribute_tag);
}


