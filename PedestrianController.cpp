#include "PedestrianController.hpp"

#include <algorithm>

PedestrianController::PedestrianController(float walkSeconds, float clearanceSeconds)
    : walkSeconds_(std::max(3.0F, walkSeconds)),
      clearanceSeconds_(std::max(0.5F, clearanceSeconds)) {}

void PedestrianController::requestCrossing() noexcept {
    ++totalRequests_;
    ++pendingRequests_;
}

float PedestrianController::remainingSeconds() const noexcept {
    const float duration = state_ == PedestrianState::Walk ? walkSeconds_ : clearanceSeconds_;
    return std::max(0.0F, duration - elapsed_);
}

bool PedestrianController::beginWalk() noexcept {
    if (state_ != PedestrianState::DontWalk || pendingRequests_ == 0) {
        return false;
    }
    --pendingRequests_;
    elapsed_ = 0.0F;
    state_ = PedestrianState::Walk;
    return true;
}

bool PedestrianController::update(float dt) noexcept {
    if (dt <= 0.0F || state_ == PedestrianState::DontWalk) {
        return false;
    }
    elapsed_ += dt;
    if (state_ == PedestrianState::Walk && elapsed_ >= walkSeconds_) {
        elapsed_ = 0.0F;
        state_ = PedestrianState::Clearance;
        return false;
    }
    if (state_ == PedestrianState::Clearance && elapsed_ >= clearanceSeconds_) {
        elapsed_ = 0.0F;
        state_ = PedestrianState::DontWalk;
        ++totalServed_;
        return true;
    }
    return false;
}

void PedestrianController::reset() noexcept {
    elapsed_ = 0.0F;
    pendingRequests_ = 0;
    totalRequests_ = 0;
    totalServed_ = 0;
    state_ = PedestrianState::DontWalk;
}
