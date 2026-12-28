#include "StatisticsManager.hpp"

#include <algorithm>
#include <fstream>
#include <system_error>

void StatisticsManager::reset() noexcept {
    vehiclesGenerated_ = 0;
    vehiclesPassed_ = 0;
    emergencyRequests_ = 0;
    emergenciesServed_ = 0;
    pedestrianRequests_ = 0;
    pedestrianCrossingsServed_ = 0;
    maximumTotalQueue_ = 0;
    maximumQueueByDirection_.fill(0);
    totalWaitSeconds_ = 0.0;
    sampleElapsed_ = 0.0F;
    history_.clear();
}

void StatisticsManager::recordVehicleGenerated(const Vehicle& vehicle) noexcept {
    ++vehiclesGenerated_;
    if (vehicle.kind() == VehicleKind::Emergency) {
        ++emergencyRequests_;
    }
}

void StatisticsManager::recordVehiclePassed(const Vehicle& vehicle) noexcept {
    ++vehiclesPassed_;
    totalWaitSeconds_ += vehicle.waitingSeconds();
}

void StatisticsManager::recordEmergencyServed() noexcept {
    ++emergenciesServed_;
}

void StatisticsManager::recordPedestrianRequest() noexcept {
    ++pedestrianRequests_;
}

void StatisticsManager::recordPedestrianServed() noexcept {
    ++pedestrianCrossingsServed_;
}

void StatisticsManager::update(float dt, float simulationSeconds, const Intersection& intersection,
                               ControlMode mode) {
    std::size_t total = 0;
    for (Direction direction : AllDirections) {
        const auto count = intersection.lane(direction).size();
        maximumQueueByDirection_[indexOf(direction)] =
            std::max(maximumQueueByDirection_[indexOf(direction)], count);
        total += count;
    }
    maximumTotalQueue_ = std::max(maximumTotalQueue_, total);

    sampleElapsed_ += dt;
    if (sampleElapsed_ >= SampleInterval) {
        sampleElapsed_ = 0.0F;
        capture(simulationSeconds, intersection, mode);
        if (history_.size() > MaximumSamples) {
            history_.erase(history_.begin(), history_.begin() + 300);
        }
    }
}

bool StatisticsManager::exportCsv(const std::filesystem::path& path) const {
    std::error_code error;
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path(), error);
        if (error) {
            return false;
        }
    }
    std::ofstream file(path, std::ios::out | std::ios::trunc);
    if (!file) {
        return false;
    }

    file << "Metric,Value\n"
         << "vehicles_generated," << vehiclesGenerated_ << '\n'
         << "vehicles_passed," << vehiclesPassed_ << '\n'
         << "average_wait_seconds," << averageWaitSeconds() << '\n'
         << "maximum_total_queue," << maximumTotalQueue_ << '\n'
         << "emergency_requests," << emergencyRequests_ << '\n'
         << "emergencies_served," << emergenciesServed_ << '\n'
         << "pedestrian_requests," << pedestrianRequests_ << '\n'
         << "pedestrian_crossings_served," << pedestrianCrossingsServed_ << "\n\n";
    file << "direction,current_queue,maximum_queue,density_percent\n";
    for (Direction direction : AllDirections) {
        const auto index = indexOf(direction);
        const auto current = history_.empty() ? 0 : history_.back().queues[index];
        const auto currentDensity = history_.empty() ? 0.0F : history_.back().densities[index];
        file << toString(direction) << ',' << current << ',' << maximumQueueByDirection_[index]
             << ',' << currentDensity * 100.0F << '\n';
    }
    file << "\ntime_seconds,mode,ns_signal,ew_signal,north_queue,south_queue,east_queue,west_queue,"
            "vehicles_generated,vehicles_passed,average_wait_seconds\n";
    for (const auto& sample : history_) {
        file << sample.simulationSeconds << ',' << toString(sample.mode) << ','
             << toString(sample.northSouthSignal) << ',' << toString(sample.eastWestSignal);
        for (auto count : sample.queues) {
            file << ',' << count;
        }
        file << ',' << sample.vehiclesGenerated << ',' << sample.vehiclesPassed << ','
             << sample.averageWaitSeconds << '\n';
    }
    return file.good();
}

float StatisticsManager::averageWaitSeconds() const noexcept {
    return vehiclesPassed_ == 0 ? 0.0F
                                : static_cast<float>(totalWaitSeconds_ / vehiclesPassed_);
}

std::size_t StatisticsManager::maximumQueue(Direction direction) const noexcept {
    return maximumQueueByDirection_[indexOf(direction)];
}

std::size_t StatisticsManager::vehiclesWaiting(const Intersection& intersection) const noexcept {
    return intersection.totalQueued();
}

float StatisticsManager::density(Direction direction, const Intersection& intersection) const noexcept {
    constexpr float VisualCapacity = 10.0F;
    return std::clamp(static_cast<float>(intersection.lane(direction).size()) / VisualCapacity,
                      0.0F, 1.0F);
}

void StatisticsManager::capture(float simulationSeconds, const Intersection& intersection,
                                ControlMode mode) {
    StatsSnapshot sample;
    sample.simulationSeconds = simulationSeconds;
    sample.vehiclesGenerated = vehiclesGenerated_;
    sample.vehiclesPassed = vehiclesPassed_;
    sample.averageWaitSeconds = averageWaitSeconds();
    sample.emergencyRequests = emergencyRequests_;
    sample.emergenciesServed = emergenciesServed_;
    sample.pedestrianRequests = pedestrianRequests_;
    sample.pedestrianCrossingsServed = pedestrianCrossingsServed_;
    sample.mode = mode;
    sample.northSouthSignal = intersection.signal(MovementGroup::NorthSouth).state();
    sample.eastWestSignal = intersection.signal(MovementGroup::EastWest).state();
    for (Direction direction : AllDirections) {
        const auto index = indexOf(direction);
        sample.queues[index] = intersection.lane(direction).size();
        sample.densities[index] = density(direction, intersection);
    }
    history_.push_back(sample);
}
