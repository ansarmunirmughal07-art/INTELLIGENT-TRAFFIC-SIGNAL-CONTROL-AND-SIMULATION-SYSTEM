#include "AdaptiveController.hpp"

#include <algorithm>
#include <cmath>

AdaptiveController::AdaptiveController(float minimumGreen, float maximumGreen,
                                       float maximumRed)
    : minimumGreen_(std::max(5.0F, minimumGreen)),
      maximumGreen_(std::max(minimumGreen_, maximumGreen)),
      maximumRed_(std::max(8.0F, maximumRed)) {}

float AdaptiveController::waitingAge(MovementGroup group) const noexcept {
    return waitingAge_[indexOf(group)];
}

void AdaptiveController::observe(float dt, const Intersection& intersection) {
    for (MovementGroup group : AllMovementGroups) {
        auto& age = waitingAge_[indexOf(group)];
        age = intersection.queueCount(group) == 0 ? 0.0F : age + dt;
    }
}

MovementGroup AdaptiveController::chooseNextMovement(const Intersection& intersection) {
    const auto nsCount = intersection.queueCount(MovementGroup::NorthSouth);
    const auto ewCount = intersection.queueCount(MovementGroup::EastWest);
    const float nsAge = waitingAge(MovementGroup::NorthSouth);
    const float ewAge = waitingAge(MovementGroup::EastWest);

    if (nsCount == 0 && ewCount == 0) {
        return otherGroup(currentGroup_);
    }
    if (nsCount == 0) {
        return MovementGroup::EastWest;
    }
    if (ewCount == 0) {
        return MovementGroup::NorthSouth;
    }

    const bool nsOverdue = nsAge >= maximumRed_;
    const bool ewOverdue = ewAge >= maximumRed_;
    if (nsOverdue || ewOverdue) {
        if (nsOverdue && ewOverdue) {
            if (std::abs(nsAge - ewAge) < 0.01F) {
                return otherGroup(lastServed_);
            }
            return nsAge > ewAge ? MovementGroup::NorthSouth : MovementGroup::EastWest;
        }
        return nsOverdue ? MovementGroup::NorthSouth : MovementGroup::EastWest;
    }

    const float nsScore = static_cast<float>(nsCount) * 5.0F + std::min(nsAge, maximumRed_) * 0.18F;
    const float ewScore = static_cast<float>(ewCount) * 5.0F + std::min(ewAge, maximumRed_) * 0.18F;
    if (std::abs(nsScore - ewScore) < 0.01F) {
        return otherGroup(lastServed_);
    }
    return nsScore > ewScore ? MovementGroup::NorthSouth : MovementGroup::EastWest;
}

float AdaptiveController::greenDuration(const Intersection& intersection,
                                        MovementGroup group) const {
    const float queue = static_cast<float>(intersection.queueCount(group));
    const float demandDuration = minimumGreen_ + secondsPerVehicle_ * queue;
    return std::clamp(demandDuration, minimumGreen_, maximumGreen_);
}

void AdaptiveController::onGroupActivated(MovementGroup group) noexcept {
    lastServed_ = group;
    waitingAge_[indexOf(group)] = 0.0F;
}
