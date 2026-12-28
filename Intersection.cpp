#include "Intersection.hpp"

Intersection::Intersection()
    : lanes_{TrafficLane{Direction::North}, TrafficLane{Direction::South},
             TrafficLane{Direction::East}, TrafficLane{Direction::West}},
      signals_{TrafficSignal{MovementGroup::NorthSouth, SignalState::Red},
               TrafficSignal{MovementGroup::EastWest, SignalState::Red}} {}

TrafficLane& Intersection::lane(Direction direction) noexcept {
    return lanes_[indexOf(direction)];
}

const TrafficLane& Intersection::lane(Direction direction) const noexcept {
    return lanes_[indexOf(direction)];
}

TrafficSignal& Intersection::signal(MovementGroup group) noexcept {
    return signals_[indexOf(group)];
}

const TrafficSignal& Intersection::signal(MovementGroup group) const noexcept {
    return signals_[indexOf(group)];
}

std::size_t Intersection::queueCount(MovementGroup group) const noexcept {
    std::size_t count = 0;
    for (Direction direction : AllDirections) {
        if (movementGroup(direction) == group) {
            count += lane(direction).size();
        }
    }
    return count;
}

std::size_t Intersection::totalQueued() const noexcept {
    std::size_t count = 0;
    for (const auto& currentLane : lanes_) {
        count += currentLane.size();
    }
    return count;
}

bool Intersection::conflictZoneClear() const noexcept {
    return conflictOccupancy_[0] == 0 && conflictOccupancy_[1] == 0;
}

bool Intersection::hasEmergencyRequest() const noexcept {
    return !emergencyRequests_.empty();
}

const EmergencyRequest* Intersection::nextEmergencyRequest() const noexcept {
    return emergencyRequests_.empty() ? nullptr : &emergencyRequests_.top();
}

std::optional<EmergencyRequest> Intersection::takeEmergencyRequest() {
    if (emergencyRequests_.empty()) {
        return std::nullopt;
    }
    EmergencyRequest request = emergencyRequests_.top();
    emergencyRequests_.pop();
    return request;
}

void Intersection::submitEmergencyRequest(EmergencyRequest request) {
    emergencyRequests_.push(request);
}

void Intersection::setConflictOccupancy(MovementGroup group, std::size_t count) noexcept {
    conflictOccupancy_[indexOf(group)] = count;
}

void Intersection::setAllRed() noexcept {
    signals_[0].setState(SignalState::Red);
    signals_[1].setState(SignalState::Red);
}
