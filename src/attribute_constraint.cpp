#include "attribute_constraint.h"

#include "attribute_system.h"

void AttributeConstraint::_bind_methods() {
    GDVIRTUAL_BIND(_constrain, "attribute_tag", "new_value", "attribute_system");
}

float AttributeConstraint::constrain(
        const StringName& p_attribute_tag,
        float p_new_value,
        AttributeSystem* p_attribute_system
) {
    float result = p_new_value;

    GDVIRTUAL_CALL(_constrain, p_attribute_tag, p_new_value, p_attribute_system, result);

    return result;
}