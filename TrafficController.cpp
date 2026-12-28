#include "TrafficController.hpp"

#include <algorithm>

void TrafficController::update(float dt, Intersection& intersection) {
    if (dt <= 0.0F || readyForModeSwitch_) {
        return;
    }
    dt = std::min(dt, 0.05F);
    observe(dt, intersection);
    serviceEmergencyRequest(intersection);

    switch (phase_) {
    case ControllerPhase::Green:
        phaseElapsed_ += dt;
        if (modeSwitchRequested_ && !hasActiveEmergency()) {
            enterYellow(intersection, currentGroup_);
        } else if (!hasActiveEmergency() && phaseElapsed_ >= phaseDuration_) {
            nextGroup_ = chooseNextMovement(intersection);
            enterYellow(intersection, nextGroup_);
        }
        break;
    case ControllerPhase::Yellow:
        phaseElapsed_ += dt;
        if (phaseElapsed_ >= phaseDuration_) {
            enterAllRed(intersection);
        }
        break;
    case ControllerPhase::AllRed:
        phaseElapsed_ += dt;
        if (phaseElapsed_ >= phaseDuration_ && intersection.conflictZoneClear()) {
            if (modeSwitchRequested_ && !hasActiveEmergency()) {
                readyForModeSwitch_ = true;
            } else if (!hasActiveEmergency() && intersection.pedestrians().hasPendingRequest() &&
                       !intersection.hasEmergencyRequest()) {
                if (intersection.pedestrians().beginWalk()) {
                    phase_ = ControllerPhase::PedestrianWalk;
                    phaseElapsed_ = 0.0F;
                    phaseDuration_ = 8.0F;
                } else {
                    activateGreen(intersection, nextGroup_);
                }
            } else {
                activateGreen(intersection, nextGroup_);
            }
        }
        break;
    case ControllerPhase::PedestrianWalk:
        phaseElapsed_ += dt;
        if (intersection.pedestrians().update(dt)) {
            enterAllRed(intersection);
        }
        break;
    }
}

void TrafficController::observe(float, const Intersection&) {}

void TrafficController::reset(Intersection& intersection) {
    modeSwitchRequested_ = false;
    readyForModeSwitch_ = false;
    activeEmergencyId_.reset();
    currentGroup_ = MovementGroup::NorthSouth;
    nextGroup_ = MovementGroup::NorthSouth;
    phase_ = ControllerPhase::AllRed;
    phaseElapsed_ = 0.0F;
    phaseDuration_ = allRedDuration_;
    intersection.setAllRed();
}

void TrafficController::requestSafeModeSwitch() noexcept {
    modeSwitchRequested_ = true;
}

float TrafficController::phaseRemaining() const noexcept {
    return std::max(0.0F, phaseDuration_ - phaseElapsed_);
}

void TrafficController::onVehiclePassed(VehicleId id) noexcept {
    if (activeEmergencyId_ == id) {
        activeEmergencyId_.reset();
        phaseElapsed_ = 0.0F;
        phaseDuration_ = 1.0F;
    }
}

void TrafficController::onGroupActivated(MovementGroup) noexcept {}

void TrafficController::setActiveEmergency(std::optional<VehicleId> id) noexcept {
    activeEmergencyId_ = id;
}

void TrafficController::serviceEmergencyRequest(Intersection& intersection) {
    if (hasActiveEmergency() || phase_ == ControllerPhase::PedestrianWalk ||
        !intersection.hasEmergencyRequest()) {
        return;
    }

    auto request = intersection.takeEmergencyRequest();
    if (!request.has_value()) {
        return;
    }
    const MovementGroup target = movementGroup(request->approach);
    if (!intersection.lane(request->approach).promoteEmergency(request->vehicleId)) {
        return;
    }

    setActiveEmergency(request->vehicleId);
    nextGroup_ = target;
    if (phase_ == ControllerPhase::Green && currentGroup_ != target) {
        enterYellow(intersection, target);
    } else if (phase_ == ControllerPhase::Green) {
        phaseElapsed_ = 0.0F;
        phaseDuration_ = 3600.0F;
    }
}

void TrafficController::enterYellow(Intersection& intersection, MovementGroup target) {
    nextGroup_ = target;
    intersection.setAllRed();
    intersection.signal(currentGroup_).setState(SignalState::Yellow);
    phase_ = ControllerPhase::Yellow;
    phaseElapsed_ = 0.0F;
    phaseDuration_ = yellowDuration_;
}

void TrafficController::enterAllRed(Intersection& intersection) {
    intersection.setAllRed();
    phase_ = ControllerPhase::AllRed;
    phaseElapsed_ = 0.0F;
    phaseDuration_ = allRedDuration_;
}

void TrafficController::activateGreen(Intersection& intersection, MovementGroup group) {
    intersection.setAllRed();
    currentGroup_ = group;
    intersection.signal(group).setState(SignalState::Green);
    phase_ = ControllerPhase::Green;
    phaseElapsed_ = 0.0F;
    phaseDuration_ = hasActiveEmergency() ? 3600.0F : greenDuration(intersection, group);
    onGroupActivated(group);
}
