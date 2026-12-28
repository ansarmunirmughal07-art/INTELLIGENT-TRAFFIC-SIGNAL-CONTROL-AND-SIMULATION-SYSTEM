cmake_minimum_required(VERSION 3.28)

project(DSOOP_Traffic_Simulator VERSION 1.0.0 LANGUAGES CXX)

include(CTest)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SFML 3.1 CONFIG REQUIRED COMPONENTS Graphics)

add_executable(traffic_simulator
    src/AdaptiveController.cpp
    src/Application.cpp
    src/EmergencyVehicle.cpp
    src/FixedTimeController.cpp
    src/Intersection.cpp
    src/main.cpp
    src/PedestrianController.cpp
    src/Simulation.cpp
    src/StatisticsManager.cpp
    src/TrafficLane.cpp
    src/TrafficController.cpp
    src/TrafficSignal.cpp
    src/Vehicle.cpp
)

target_include_directories(traffic_simulator PRIVATE include)

target_link_libraries(traffic_simulator PRIVATE SFML::Graphics)

if(MSVC)
    target_compile_options(traffic_simulator PRIVATE /W4 /permissive-)
else()
    target_compile_options(traffic_simulator PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Copy the runtime DLLs selected by the active build configuration next to the executable.
add_custom_command(TARGET traffic_simulator POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_RUNTIME_DLLS:traffic_simulator>
        $<TARGET_FILE_DIR:traffic_simulator>
    COMMAND_EXPAND_LISTS
)

if(BUILD_TESTING)
    add_executable(traffic_simulation_tests
        tests/simulation_tests.cpp
        src/AdaptiveController.cpp
        src/EmergencyVehicle.cpp
        src/FixedTimeController.cpp
        src/Intersection.cpp
        src/PedestrianController.cpp
        src/Simulation.cpp
        src/StatisticsManager.cpp
        src/TrafficController.cpp
        src/TrafficLane.cpp
        src/TrafficSignal.cpp
        src/Vehicle.cpp
    )
    target_include_directories(traffic_simulation_tests PRIVATE include)
    if(MSVC)
        target_compile_options(traffic_simulation_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(traffic_simulation_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    foreach(test_case IN ITEMS
            lane_queue
            vehicle_motion
            fixed_control
            adaptive_demand
            adaptive_fairness
            emergency_priority
            pedestrian_phase
            random_traffic
            safe_mode_switch
            lifecycle
            statistics_csv)
        add_test(NAME traffic_${test_case} COMMAND traffic_simulation_tests ${test_case})
    endforeach()
endif()
