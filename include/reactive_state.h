#pragma once

#include <vector>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/callable.hpp>
#include "attribute_handle.h"
#include "godot_cpp/classes/wrapped.hpp"

using namespace godot;

struct AttributeInstance;

class ReactiveState : public RefCounted {
    GDCLASS(ReactiveState, RefCounted)

private:
    std::vector<Ref<AttributeHandle>> _source_handles;
    Callable _on_source_dirtied;

protected:
    static void _bind_methods() {}

public:
    ReactiveState() = default;
    ReactiveState(std::vector<Ref<AttributeHandle>> p_handles, Callable p_callable)
        : _source_handles(std::move(p_handles)), _on_source_dirtied(p_callable) {}
    
    void connect() {
        for (Ref<AttributeHandle>& handle : _source_handles) {
            handle->connect("value_dirtied", _on_source_dirtied);
        }
    }
    void disconnect() {
        for (Ref<AttributeHandle>& handle : _source_handles) {
            if (handle.is_valid() && 
            handle->is_connected("value_dirtied", _on_source_dirtied)) {
                handle->disconnect("value_dirtied", _on_source_dirtied);
            }
        }
    }

    bool has_dependencies() const { return !_source_handles.empty(); }

    void add_handle(Ref<AttributeHandle> p_handle) {
        for (const Ref<AttributeHandle>& handle : _source_handles) {
            if (handle == p_handle) return;
        }

        _source_handles.push_back(std::move(p_handle));
    }

    void set_callable(Callable p_callable) {
        _on_source_dirtied = std::move(p_callable);
    }

};