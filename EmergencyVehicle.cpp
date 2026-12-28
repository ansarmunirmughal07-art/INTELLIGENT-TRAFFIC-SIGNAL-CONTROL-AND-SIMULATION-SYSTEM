#include "EmergencyVehicle.hpp"

EmergencyVehicle::EmergencyVehicle(VehicleId id, Direction approach, int priorityLevel)
    : Vehicle(id, approach, 156.0F, 125.0F, 250.0F),
      priorityLevel_(priorityLevel) {}

VehicleKind EmergencyVehicle::kind() const noexcept {
    return VehicleKind::Emergency;
}
