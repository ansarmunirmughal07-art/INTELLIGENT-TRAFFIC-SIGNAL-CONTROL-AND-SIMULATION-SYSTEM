#include "Vehicle.hpp"

#include <algorithm>
#include <cmath>

Vehicle::Vehicle(VehicleId id, Direction approach, float maximumSpeed,
                 float acceleration, float braking)
    : id_(id), approach_(approach), maximumSpeed_(maximumSpeed),
      acceleration_(acceleration), braking_(braking) {}

VehicleKind Vehicle::kind() const noexcept {
    return VehicleKind::Regular;
}

void Vehicle::setProgress(float value) noexcept {
    progress_ = value;
}

void Vehicle::approachTarget(float target, float dt) noexcept {
    if (dt <= 0.0F) {
        return;
    }
    const float gap = target - progress_;
    if (gap <= 0.15F) {
        progress_ = target;
        speed_ = 0.0F;
        return;
    }

    const float safeSpeed = std::sqrt(std::max(0.0F, 2.0F * braking_ * gap));
    const float oldSpeed = speed_;
    if (speed_ < safeSpeed) {
        speed_ = std::min(safeSpeed, speed_ + acceleration_ * dt);
    } else {
        speed_ = std::max(safeSpeed, speed_ - braking_ * dt);
    }
    const float distance = std::min(gap, (oldSpeed + speed_) * 0.5F * dt);
    progress_ += distance;
    if (gap - distance <= 0.2F) {
        progress_ = target;
        speed_ = 0.0F;
    }
}

void Vehicle::advanceOnGreen(float dt, float maximumAllowedProgress) noexcept {
    if (dt <= 0.0F) {
        return;
    }
    const float gap = maximumAllowedProgress - progress_;
    if (gap <= 0.05F) {
        speed_ = 0.0F;
        return;
    }

    const float safeSpeed = std::sqrt(std::max(0.0F, 2.0F * braking_ * gap));
    const float targetSpeed = std::min(maximumSpeed_, safeSpeed);
    const float oldSpeed = speed_;
    if (speed_ < targetSpeed) {
        speed_ = std::min(targetSpeed, speed_ + acceleration_ * dt);
    } else {
        speed_ = std::max(targetSpeed, speed_ - braking_ * dt);
    }
    progress_ += std::min(gap, (oldSpeed + speed_) * 0.5F * dt);
}

void Vehicle::recordWaiting(float dt) noexcept {
    if (dt > 0.0F) {
        waitingSeconds_ += dt;
    }
}
