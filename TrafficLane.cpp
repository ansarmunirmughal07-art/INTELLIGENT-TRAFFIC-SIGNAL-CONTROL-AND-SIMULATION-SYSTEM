#include "TrafficLane.hpp"

#include <algorithm>

TrafficLane::TrafficLane(Direction direction) : direction_(direction) {}

std::optional<VehicleId> TrafficLane::front() const {
    return waiting_.empty() ? std::nullopt : std::optional<VehicleId>{waiting_.front()};
}

std::optional<VehicleId> TrafficLane::back() const {
    return waiting_.empty() ? std::nullopt : std::optional<VehicleId>{waiting_.back()};
}

std::vector<VehicleId> TrafficLane::waitingSnapshot() const {
    std::vector<VehicleId> result;
    auto copy = waiting_;
    result.reserve(copy.size());
    while (!copy.empty()) {
        result.push_back(copy.front());
        copy.pop();
    }
    return result;
}

const std::vector<VehicleId>& TrafficLane::activeVehicles() const noexcept {
    return active_;
}

bool TrafficLane::canRelease(float now, bool green, bool atStopLine) const noexcept {
    return green && atStopLine && !waiting_.empty() && now >= nextReleaseTime_;
}

void TrafficLane::enqueue(VehicleId id) {
    waiting_.push(id);
}

std::optional<VehicleId> TrafficLane::releaseFront(float now) {
    if (waiting_.empty()) {
        return std::nullopt;
    }
    const VehicleId result = waiting_.front();
    waiting_.pop();
    nextReleaseTime_ = now + dischargeHeadway_;
    return result;
}

bool TrafficLane::promoteEmergency(VehicleId id) {
    std::vector<VehicleId> retained;
    bool found = false;
    while (!waiting_.empty()) {
        const VehicleId current = waiting_.front();
        waiting_.pop();
        if (current == id) {
            found = true;
        } else {
            retained.push_back(current);
        }
    }
    if (!found) {
        for (VehicleId current : retained) {
            waiting_.push(current);
        }
        return false;
    }
    waiting_.push(id);
    for (VehicleId current : retained) {
        waiting_.push(current);
    }
    return true;
}

void TrafficLane::addActive(VehicleId id) {
    active_.push_back(id);
}

void TrafficLane::removeActive(VehicleId id) {
    active_.erase(std::remove(active_.begin(), active_.end(), id), active_.end());
}

void TrafficLane::clear() {
    waiting_ = {};
    active_.clear();
    nextReleaseTime_ = 0.0F;
}
