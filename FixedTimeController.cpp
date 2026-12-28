#include "FixedTimeController.hpp"

#include <algorithm>

FixedTimeController::FixedTimeController(float northSouthGreen, float eastWestGreen)
    : northSouthGreen_(std::max(5.0F, northSouthGreen)),
      eastWestGreen_(std::max(5.0F, eastWestGreen)) {}

MovementGroup FixedTimeController::chooseNextMovement(const Intersection&) {
    return otherGroup(currentGroup_);
}

float FixedTimeController::greenDuration(const Intersection&, MovementGroup group) const {
    return group == MovementGroup::NorthSouth ? northSouthGreen_ : eastWestGreen_;
}
