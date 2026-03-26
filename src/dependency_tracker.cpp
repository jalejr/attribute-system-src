#include "dependency_tracker.h"
#include "attribute_handle.h"
#include "attribute_instance.h"
#include "reactive_state.h"

using namespace godot;

void DependencyTracker::record(AttributeInstance* p_instance) {
    if (!_active_state) return;
    if (!p_instance || !p_instance->handle.is_valid()) return;
    if (p_instance == _original_attribute) return;

    Ref<AttributeHandle> handle(p_instance->handle);

    _active_state->add_handle(handle);
}