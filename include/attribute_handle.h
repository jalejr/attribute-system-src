#pragma once

#include "godot_cpp/classes/wrapped.hpp"
#include <godot_cpp/classes/ref_counted.hpp>

using namespace godot;

class AttributeHandle : public RefCounted {
    GDCLASS(AttributeHandle, RefCounted)

protected:
    static void _bind_methods();

public:
    AttributeHandle() = default;

    void emit_value_dirtied();
    void emit_value_changed(float old_value, float new_value);
};