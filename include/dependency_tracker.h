#pragma once

#include "attribute_instance.h"
#include "godot_cpp/core/error_macros.hpp"

using namespace godot;

struct AttributeInstance;
class ReactiveState;

class DependencyTracker {
    ReactiveState* _active_state = nullptr;
    AttributeInstance* _original_attribute = nullptr;

    DependencyTracker() = default;

public:
    DependencyTracker(const DependencyTracker&) = delete;
    DependencyTracker& operator=(const DependencyTracker&) = delete;

    static DependencyTracker& get() {
        static DependencyTracker instance;
        return instance;
    }

    void set_active(ReactiveState* p_state, AttributeInstance* p_original_attribute) { 
        _active_state = p_state; 
        _original_attribute = p_original_attribute;
    }
    void clear() { _active_state = nullptr; _original_attribute = nullptr; }

    void record(AttributeInstance* p_instance);
    ReactiveState* get_active() const { return _active_state; }
};

struct TrackerScope {
    explicit TrackerScope(ReactiveState* p_state, AttributeInstance* p_original_attribute) {
        ERR_FAIL_COND_MSG(
            DependencyTracker::get().get_active() != nullptr, 
            "TrackerScope: nested tracking scope detected."
            "_compute must not call another tracked _compute");
        DependencyTracker::get().set_active(p_state, p_original_attribute);
    }

    ~TrackerScope() {
        DependencyTracker::get().clear();
    }
};