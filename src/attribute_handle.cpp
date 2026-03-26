#include "attribute_handle.h"

using namespace godot;

void AttributeHandle::_bind_methods() {
    ADD_SIGNAL(MethodInfo("value_dirtied"));
    ADD_SIGNAL(MethodInfo("value_changed",
        PropertyInfo(Variant::FLOAT, "old_value"),
        PropertyInfo(Variant::FLOAT, "new_value")));
}

void AttributeHandle::emit_value_dirtied() {
    emit_signal("value_dirtied");
}

void AttributeHandle::emit_value_changed(float p_old_value, float p_new_value) {
    emit_signal("value_changed", p_old_value, p_new_value);
}