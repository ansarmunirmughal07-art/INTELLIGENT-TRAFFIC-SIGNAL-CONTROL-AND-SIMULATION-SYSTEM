# MTS-222 Intelligent Traffic Signal Simulator

A C++17 and SFML 3.1 desktop simulation of a four-way, straight-through intersection. The project compares fixed-time and adaptive signal control and includes random traffic arrivals, emergency priority, protected pedestrian crossings, live statistics, and CSV export.

## Implemented features

- Four approach lanes with spaced vehicles, stop lines, crosswalks, and visible signal heads.
- Vehicle and emergency-vehicle classes, FIFO lane queues, random arrivals, acceleration, stopping, and discharge headway.
- Fixed-time and adaptive control with green, yellow, and all-red clearance phases.
- Adaptive phase timing from current queue demand, bounded green durations, waiting-age tracking, and maximum-red fairness.
- Priority queue for emergency requests, safe signal transitions, and return to normal control after emergency service.
- Queued pedestrian requests, protected WALK and clearance intervals, and vehicle red signals during crossings.
- Live vehicle, queue, density, wait, emergency, and pedestrian metrics. Sampled history is exported as CSV.
- Mouse controls and keyboard shortcuts. See below.

The movement model supports straight-through traffic in two non-conflicting groups: north–south and east–west. Turning movements are outside the current scope.

## Requirements

- Windows x64
- Visual Studio 2022 C++ Build Tools (MSVC)
- CMake 3.28 or newer
- SFML 3.1.0 x64 built for Visual Studio 2022

The verified setup used MSVC 19.44.35222, CMake 3.31.6, and SFML 3.1.0. Set `SFML_DIR` to the directory containing `SFMLConfig.cmake` if CMake does not locate the SDK automatically.

## Installation

1. Install Visual Studio 2022 Build Tools with the **Desktop development with C++** workload, MSVC x64 tools, and a Windows SDK.
2. Install CMake 3.28 or newer and make `cmake` available in the Developer Command Prompt.
3. Download and extract the SFML 3.1.0 Windows x64 package built for Visual Studio 2022. Set `SFML_DIR` to its `lib/cmake/SFML` directory.
4. Open a VS 2022 Developer Command Prompt and change to this project directory.
5. Configure and build using the commands below.

## Configure and build

Open a **Developer Command Prompt for VS 2022** in this directory, then run:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
  -DSFML_DIR="C:/path/to/SFML-3.1.0/lib/cmake/SFML" `
  -DBUILD_TESTING=ON
cmake --build build --config Debug
```

The configured build copies the SFML runtime DLLs next to the application executable.

## Run

From the project directory:

```powershell
./build/Debug/traffic_simulator.exe
```

The statistics export button writes `data/traffic_statistics.csv` relative to the current working directory.

## Controls

| Action | Mouse | Keyboard |
|---|---|---|
| Start or resume | Start / Resume | Space |
| Pause | Pause | Space |
| Select fixed-time mode | Fixed time | 1 |
| Select adaptive mode | Adaptive | 2 |
| Request emergency vehicle | Add emergency | E |
| Request pedestrian crossing | Crossing request | P |
| Reset simulation | Reset | R |
| Export CSV statistics | Export statistics CSV | — |

Mode changes requested while running are applied after a safe yellow and all-red transition. A pedestrian WALK already in progress completes before an emergency movement is served.

## Automated checks

```powershell
ctest --test-dir build -C Debug --output-on-failure
```

The current test target checks FIFO and emergency queue promotion, stopping and vehicle spacing, discharge headway, fixed signal transitions, adaptive demand and maximum-red fairness, emergency priority, protected pedestrian/emergency coordination, run/pause/reset behavior, statistics sampling, and CSV output.

## Source layout

- `include/`, `src/`: Application, simulation, vehicle, lane, signal, controllers, and statistics.
- `tests/simulation_tests.cpp`: CTest model checks.
- `docs/phase-1-architecture.md`: Architecture and implementation alignment.
- `docs/technical-design.md`: Class responsibilities, data structures, traffic rules, and course requirement review.
- `docs/testing.md`: Reproducible build commands, actual test results, and report screenshot checklist.
- `docs/progress.md`: Milestones and observed verification results.
- `screenshots/README.md`: Required genuine application captures and filenames.
- `data/`: Generated statistics files.
