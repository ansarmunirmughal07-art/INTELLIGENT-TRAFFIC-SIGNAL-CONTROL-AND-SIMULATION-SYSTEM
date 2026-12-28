#include "Simulation.hpp"

#include "AdaptiveController.hpp"
#include "EmergencyVehicle.hpp"
#include "FixedTimeController.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <vector>

Simulation::Simulation() : controller_(std::make_unique<FixedTimeController>()) {
    controller_->reset(intersection_);
}

void Simulation::update(float dt) {
    if (!running() || dt <= 0.0F) {
        return;
    }
    dt = std::min(dt, 0.05F);
    elapsedSeconds_ += dt;
    generateRandomArrivals(dt);

    const auto pedestrianServedBefore = intersection_.pedestrians().totalServed();
    controller_->update(dt, intersection_);
    const auto pedestrianServedAfter = intersection_.pedestrians().totalServed();
    for (std::size_t i = pedestrianServedBefore; i < pedestrianServedAfter; ++i) {
        statistics_.recordPedestrianServed();
    }

    if (pendingMode_.has_value() && controller_->readyForModeSwitch()) {
        if (*pendingMode_ == ControlMode::Adaptive) {
            controller_ = std::make_unique<AdaptiveController>();
        } else {
            controller_ = std::make_unique<FixedTimeController>();
        }
        controller_->reset(intersection_);
        pendingMode_.reset();
    }

    for (Direction direction : AllDirections) {
        TrafficLane& currentLane = intersection_.lane(direction);
        updateWaitingLane(currentLane, dt);
        updateActiveLane(currentLane, dt);
    }
    updateConflictOccupancy();
    statistics_.update(dt, elapsedSeconds_, intersection_, controller_->mode());
}

void Simulation::start() noexcept {
    started_ = true;
    paused_ = false;
}

void Simulation::pause() noexcept {
    if (started_) {
        paused_ = true;
    }
}

void Simulation::resume() noexcept {
    if (started_) {
        paused_ = false;
    } else {
        start();
    }
}

void Simulation::reset() {
    intersection_ = Intersection{};
    controller_ = std::make_unique<FixedTimeController>();
    controller_->reset(intersection_);
    pendingMode_.reset();
    vehicles_.clear();
    statistics_.reset();
    randomEngine_.seed(0xD500222U);
    nextVehicleId_ = 1;
    elapsedSeconds_ = 0.0F;
    started_ = false;
    paused_ = true;
}

void Simulation::setMode(ControlMode requestedMode) {
    if (requestedMode == controller_->mode() && !pendingMode_.has_value()) {
        return;
    }
    if (!running()) {
        if (requestedMode == ControlMode::Adaptive) {
            controller_ = std::make_unique<AdaptiveController>();
        } else {
            controller_ = std::make_unique<FixedTimeController>();
        }
        controller_->reset(intersection_);
        pendingMode_.reset();
        return;
    }
    pendingMode_ = requestedMode;
    controller_->requestSafeModeSwitch();
}

void Simulation::requestPedestrianCrossing() noexcept {
    intersection_.pedestrians().requestCrossing();
    statistics_.recordPedestrianRequest();
}

bool Simulation::exportSummary(const std::filesystem::path& path) const {
    return statistics_.exportCsv(path);
}

VehicleId Simulation::generateEmergency(Direction direction, int priorityLevel) {
    TrafficLane& currentLane = intersection_.lane(direction);
    if (currentLane.size() >= MaximumVehiclesPerLane) {
        return 0;
    }
    const VehicleId id = nextVehicleId_++;
    auto vehicle = std::make_unique<EmergencyVehicle>(id, direction, priorityLevel);
    const float target = stopCenterProgress(direction) -
                         static_cast<float>(currentLane.size()) * QueueSlot;
    vehicle->setProgress(target);
    vehicles_.emplace(id, std::move(vehicle));
    currentLane.enqueue(id);
    intersection_.submitEmergencyRequest({id, direction, priorityLevel, elapsedSeconds_});
    statistics_.recordVehicleGenerated(*vehicles_.at(id));
    return id;
}

VehicleId Simulation::generateEmergency(int priorityLevel) {
    std::uniform_int_distribution<int> chooseDirection(0, 3);
    return generateEmergency(static_cast<Direction>(chooseDirection(randomEngine_)), priorityLevel);
}

const Vehicle* Simulation::findVehicle(VehicleId id) const noexcept {
    const auto found = vehicles_.find(id);
    return found == vehicles_.end() ? nullptr : found->second.get();
}

const std::unordered_map<VehicleId, std::unique_ptr<Vehicle>>& Simulation::vehicles() const noexcept {
    return vehicles_;
}

void Simulation::generateRandomArrivals(float dt) {
    std::poisson_distribution<int> arrivalCount(arrivalRate_ * dt);
    std::uniform_int_distribution<int> chooseDirection(0, 3);
    const int arrivals = arrivalCount(randomEngine_);
    for (int i = 0; i < arrivals; ++i) {
        const auto selected = static_cast<Direction>(chooseDirection(randomEngine_));
        (void)spawnRegular(selected);
    }
}

bool Simulation::spawnRegular(Direction direction) {
    TrafficLane& currentLane = intersection_.lane(direction);
    if (currentLane.size() >= MaximumVehiclesPerLane) {
        return false;
    }
    const VehicleId id = nextVehicleId_++;
    auto vehicle = std::make_unique<Vehicle>(id, direction, 128.0F);
    const float target = stopCenterProgress(direction) -
                         static_cast<float>(currentLane.size()) * QueueSlot;
    vehicle->setProgress(target);
    vehicles_.emplace(id, std::move(vehicle));
    currentLane.enqueue(id);
    statistics_.recordVehicleGenerated(*vehicles_.at(id));
    return true;
}

void Simulation::updateWaitingLane(TrafficLane& currentLane, float dt) {
    const auto queued = currentLane.waitingSnapshot();
    const float stopProgress = stopCenterProgress(currentLane.direction());
    for (std::size_t rank = 0; rank < queued.size(); ++rank) {
        const auto found = vehicles_.find(queued[rank]);
        if (found == vehicles_.end()) {
            continue;
        }
        Vehicle& vehicle = *found->second;
        const float target = stopProgress - static_cast<float>(rank) * QueueSlot;
        vehicle.approachTarget(target, dt);
        if (vehicle.speed() < 1.0F && std::abs(vehicle.progress() - target) < 0.75F) {
            vehicle.recordWaiting(dt);
        }
    }

    const auto headId = currentLane.front();
    if (!headId.has_value()) {
        return;
    }
    const Vehicle* head = findVehicle(*headId);
    if (head == nullptr) {
        return;
    }
    const bool green = intersection_.signal(movementGroup(currentLane.direction())).isGreen();
    const bool atStopLine = head->progress() >= stopProgress - 0.75F;
    if (currentLane.canRelease(elapsedSeconds_, green, atStopLine)) {
        if (auto released = currentLane.releaseFront(elapsedSeconds_)) {
            currentLane.addActive(*released);
        }
    }
}

void Simulation::updateActiveLane(TrafficLane& currentLane, float dt) {
    const auto active = currentLane.activeVehicles();
    float leadingProgress = std::numeric_limits<float>::infinity();
    std::vector<VehicleId> exited;

    for (VehicleId id : active) {
        auto found = vehicles_.find(id);
        if (found == vehicles_.end()) {
            exited.push_back(id);
            continue;
        }
        Vehicle& vehicle = *found->second;
        const float maxProgress = std::isfinite(leadingProgress)
                                      ? leadingProgress - QueueSlot
                                      : std::numeric_limits<float>::max();
        vehicle.advanceOnGreen(dt, maxProgress);
        leadingProgress = vehicle.progress();
        if (vehicle.progress() >= exitProgress(currentLane.direction())) {
            statistics_.recordVehiclePassed(vehicle);
            if (vehicle.kind() == VehicleKind::Emergency) {
                statistics_.recordEmergencyServed();
            }
            controller_->onVehiclePassed(id);
            exited.push_back(id);
        }
    }

    for (VehicleId id : exited) {
        currentLane.removeActive(id);
        vehicles_.erase(id);
    }
}

void Simulation::updateConflictOccupancy() {
    std::array<std::size_t, 2> occupancy{};
    for (Direction direction : AllDirections) {
        const auto& currentLane = intersection_.lane(direction);
        const float stop = stopCenterProgress(direction);
        const float clear = stop + RoadHalfWidth * 2.0F + VehicleLength;
        for (VehicleId id : currentLane.activeVehicles()) {
            const Vehicle* vehicle = findVehicle(id);
            if (vehicle != nullptr && vehicle->progress() >= stop - VehicleLength &&
                vehicle->progress() <= clear) {
                ++occupancy[indexOf(movementGroup(direction))];
            }
        }
    }
    intersection_.setConflictOccupancy(MovementGroup::NorthSouth, occupancy[0]);
    intersection_.setConflictOccupancy(MovementGroup::EastWest, occupancy[1]);
}

float Simulation::stopCenterProgress(Direction direction) noexcept {
    switch (direction) {
    case Direction::North: return CenterY - RoadHalfWidth - VehicleLength * 0.5F;
    case Direction::South: return FieldHeight - CenterY - RoadHalfWidth - VehicleLength * 0.5F;
    case Direction::West: return CenterX - RoadHalfWidth - VehicleLength * 0.5F;
    case Direction::East: return FieldWidth - CenterX - RoadHalfWidth - VehicleLength * 0.5F;
    }
    return 0.0F;
}

float Simulation::exitProgress(Direction direction) noexcept {
    return direction == Direction::North || direction == Direction::South
               ? FieldHeight + VehicleLength
               : FieldWidth + VehicleLength;
}
