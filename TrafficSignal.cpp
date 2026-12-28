#include "TrafficSignal.hpp"

TrafficSignal::TrafficSignal(MovementGroup group, SignalState state)
    : group_(group), state_(state) {}
