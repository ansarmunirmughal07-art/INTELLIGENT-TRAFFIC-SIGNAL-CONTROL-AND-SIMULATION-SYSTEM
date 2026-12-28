#include "Application.hpp"

#include <algorithm>
#include <array>
#include <filesystem>
#include <string>

namespace {
const sf::Color Background{17, 25, 34};
const sf::Color Ground{31, 46, 43};
const sf::Color Asphalt{42, 49, 57};
const sf::Color RoadEdge{89, 101, 110};
const sf::Color Marking{209, 215, 213};
const sf::Color Panel{23, 32, 43};
const sf::Color Muted{151, 165, 177};
}

Application::Application()
    : window_(sf::VideoMode({WindowWidth, WindowHeight}),
              "Intelligent Traffic Signal Simulator", sf::Style::Titlebar | sf::Style::Close) {
    window_.setFramerateLimit(60);
    window_.setVerticalSyncEnabled(true);

    const std::array<std::string, 3> fontCandidates{
        "resources/fonts/Inter-Regular.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf"};
    for (const auto& candidate : fontCandidates) {
        if (font_.openFromFile(candidate)) {
            fontLoaded_ = true;
            break;
        }
    }

    buttons_ = {
        {{934.0F, 207.0F}, {148.0F, 37.0F}, "Start", ButtonAction::Start},
        {{1094.0F, 207.0F}, {148.0F, 37.0F}, "Pause", ButtonAction::Pause},
        {{934.0F, 250.0F}, {148.0F, 37.0F}, "Resume", ButtonAction::Resume},
        {{1094.0F, 250.0F}, {148.0F, 37.0F}, "Reset", ButtonAction::Reset},
        {{934.0F, 300.0F}, {148.0F, 37.0F}, "Fixed time", ButtonAction::FixedMode},
        {{1094.0F, 300.0F}, {148.0F, 37.0F}, "Adaptive", ButtonAction::AdaptiveMode},
        {{934.0F, 344.0F}, {148.0F, 37.0F}, "Add emergency", ButtonAction::Emergency},
        {{1094.0F, 344.0F}, {148.0F, 37.0F}, "Crossing request", ButtonAction::Pedestrian},
        {{934.0F, 389.0F}, {308.0F, 37.0F}, "Export statistics CSV", ButtonAction::Export}};
}

int Application::run() {
    while (window_.isOpen()) {
        const float dt = std::min(frameClock_.restart().asSeconds(), 0.05F);
        processEvents();
        simulation_.update(dt);
        render();
    }
    return 0;
}

void Application::processEvents() {
    while (const std::optional event = window_.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window_.close();
        } else if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
            if (mouse->button == sf::Mouse::Button::Left) {
                handleClick(mouse->position);
            }
        } else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
            switch (key->code) {
            case sf::Keyboard::Key::Space:
                simulation_.running() ? simulation_.pause() : simulation_.resume();
                statusMessage_ = simulation_.running() ? "Simulation resumed." : "Simulation paused.";
                break;
            case sf::Keyboard::Key::Num1: {
                const bool queued = simulation_.running() &&
                                    simulation_.mode() != ControlMode::FixedTime;
                simulation_.setMode(ControlMode::FixedTime);
                statusMessage_ = queued ? "Fixed-time mode queued for safe clearance."
                                        : "Fixed-time mode selected.";
                break;
            }
            case sf::Keyboard::Key::Num2: {
                const bool queued = simulation_.running() &&
                                    simulation_.mode() != ControlMode::Adaptive;
                simulation_.setMode(ControlMode::Adaptive);
                statusMessage_ = queued ? "Adaptive mode queued for safe clearance."
                                        : "Adaptive mode selected.";
                break;
            }
            case sf::Keyboard::Key::E:
                statusMessage_ = simulation_.generateEmergency() == 0
                                     ? "No room for an emergency vehicle."
                                     : "Emergency request queued.";
                break;
            case sf::Keyboard::Key::P:
                simulation_.requestPedestrianCrossing();
                statusMessage_ = "Pedestrian request queued.";
                break;
            case sf::Keyboard::Key::R:
                simulation_.reset();
                statusMessage_ = "Simulation reset.";
                break;
            default:
                break;
            }
        }
    }
}

void Application::render() {
    window_.clear(Background);
    drawRoads();
    drawLaneMarkings();
    drawCrosswalks();
    drawPedestrianIndicators();

    drawSignalHead({CenterX - 188.0F, CenterY - 214.0F},
                   simulation_.intersection().signal(MovementGroup::NorthSouth).state());
    drawSignalHead({CenterX + 156.0F, CenterY + 128.0F},
                   simulation_.intersection().signal(MovementGroup::NorthSouth).state());
    drawSignalHead({CenterX + 156.0F, CenterY - 214.0F},
                   simulation_.intersection().signal(MovementGroup::EastWest).state());
    drawSignalHead({CenterX - 188.0F, CenterY + 128.0F},
                   simulation_.intersection().signal(MovementGroup::EastWest).state());
    drawVehicles();
    drawPanel();
    window_.display();
}

void Application::drawRoads() {
    sf::RectangleShape field({FieldWidth, static_cast<float>(WindowHeight)});
    field.setFillColor(Ground);
    window_.draw(field);

    sf::RectangleShape verticalRoad({RoadHalfWidth * 2.0F, static_cast<float>(WindowHeight)});
    verticalRoad.setPosition({CenterX - RoadHalfWidth, 0.0F});
    verticalRoad.setFillColor(Asphalt);
    window_.draw(verticalRoad);

    sf::RectangleShape horizontalRoad({FieldWidth, RoadHalfWidth * 2.0F});
    horizontalRoad.setPosition({0.0F, CenterY - RoadHalfWidth});
    horizontalRoad.setFillColor(Asphalt);
    window_.draw(horizontalRoad);

    const std::array<sf::RectangleShape, 4> edges{
        sf::RectangleShape({2.0F, static_cast<float>(WindowHeight)}),
        sf::RectangleShape({2.0F, static_cast<float>(WindowHeight)}),
        sf::RectangleShape({FieldWidth, 2.0F}),
        sf::RectangleShape({FieldWidth, 2.0F})};
    auto edgeTop = edges[0];
    edgeTop.setPosition({CenterX - RoadHalfWidth, 0.0F});
    edgeTop.setFillColor(RoadEdge);
    window_.draw(edgeTop);
    auto edgeBottom = edges[1];
    edgeBottom.setPosition({CenterX + RoadHalfWidth - 2.0F, 0.0F});
    edgeBottom.setFillColor(RoadEdge);
    window_.draw(edgeBottom);
    auto edgeLeft = edges[2];
    edgeLeft.setPosition({0.0F, CenterY - RoadHalfWidth});
    edgeLeft.setFillColor(RoadEdge);
    window_.draw(edgeLeft);
    auto edgeRight = edges[3];
    edgeRight.setPosition({0.0F, CenterY + RoadHalfWidth - 2.0F});
    edgeRight.setFillColor(RoadEdge);
    window_.draw(edgeRight);

    sf::RectangleShape intersection({RoadHalfWidth * 2.0F, RoadHalfWidth * 2.0F});
    intersection.setPosition({CenterX - RoadHalfWidth, CenterY - RoadHalfWidth});
    intersection.setFillColor(Asphalt);
    window_.draw(intersection);
}

void Application::drawLaneMarkings() {
    for (float y = 18.0F; y < CenterY - RoadHalfWidth - 16.0F; y += 33.0F) {
        sf::RectangleShape dash({3.0F, 17.0F});
        dash.setFillColor(Marking);
        dash.setPosition({CenterX, y});
        window_.draw(dash);

        auto lowerDash = dash;
        lowerDash.setPosition({CenterX, CenterY + RoadHalfWidth + y});
        window_.draw(lowerDash);
    }
    for (float x = 18.0F; x < CenterX - RoadHalfWidth - 16.0F; x += 33.0F) {
        sf::RectangleShape dash({17.0F, 3.0F});
        dash.setFillColor(Marking);
        dash.setPosition({x, CenterY});
        window_.draw(dash);

        auto rightDash = dash;
        rightDash.setPosition({CenterX + RoadHalfWidth + x, CenterY});
        window_.draw(rightDash);
    }

    drawText("NORTH", 13, {CenterX - 24.0F, 18.0F}, Muted);
    drawText("SOUTH", 13, {CenterX - 25.0F, 765.0F}, Muted);
    drawText("WEST", 13, {18.0F, CenterY + 153.0F}, Muted);
    drawText("EAST", 13, {FieldWidth - 66.0F, CenterY - 173.0F}, Muted);
}

void Application::drawCrosswalks() {
    const float stripeWidth = 12.0F;
    const float stripeGap = 8.0F;
    const auto pedestrianState = simulation_.intersection().pedestrians().state();
    const sf::Color stripeColor = pedestrianState == PedestrianState::Walk
                                      ? sf::Color{125, 225, 166}
                                      : (pedestrianState == PedestrianState::Clearance
                                             ? sf::Color{255, 194, 82}
                                             : Marking);
    for (float x = CenterX - RoadHalfWidth + 11.0F;
         x < CenterX + RoadHalfWidth - 10.0F; x += stripeWidth + stripeGap) {
        sf::RectangleShape stripe({stripeWidth, 28.0F});
        stripe.setFillColor(stripeColor);
        stripe.setPosition({x, CenterY - RoadHalfWidth - 43.0F});
        window_.draw(stripe);
        stripe.setPosition({x, CenterY + RoadHalfWidth + 15.0F});
        window_.draw(stripe);
    }
    for (float y = CenterY - RoadHalfWidth + 11.0F;
         y < CenterY + RoadHalfWidth - 10.0F; y += stripeWidth + stripeGap) {
        sf::RectangleShape stripe({28.0F, stripeWidth});
        stripe.setFillColor(stripeColor);
        stripe.setPosition({CenterX - RoadHalfWidth - 43.0F, y});
        window_.draw(stripe);
        stripe.setPosition({CenterX + RoadHalfWidth + 15.0F, y});
        window_.draw(stripe);
    }

    sf::RectangleShape stopBar({RoadHalfWidth * 2.0F, 5.0F});
    stopBar.setFillColor(sf::Color{244, 246, 243});
    stopBar.setPosition({CenterX - RoadHalfWidth, CenterY - RoadHalfWidth + 1.0F});
    window_.draw(stopBar);
    stopBar.setPosition({CenterX - RoadHalfWidth, CenterY + RoadHalfWidth - 6.0F});
    window_.draw(stopBar);

    sf::RectangleShape sideStopBar({5.0F, RoadHalfWidth * 2.0F});
    sideStopBar.setFillColor(sf::Color{244, 246, 243});
    sideStopBar.setPosition({CenterX - RoadHalfWidth + 1.0F, CenterY - RoadHalfWidth});
    window_.draw(sideStopBar);
    sideStopBar.setPosition({CenterX + RoadHalfWidth - 6.0F, CenterY - RoadHalfWidth});
    window_.draw(sideStopBar);
}

void Application::drawPedestrianIndicators() {
    const auto pedestrianState = simulation_.intersection().pedestrians().state();
    const bool walkActive = pedestrianState == PedestrianState::Walk;
    const sf::Color activeColor = walkActive ? sf::Color{56, 205, 146}
                                  : (pedestrianState == PedestrianState::Clearance
                                         ? sf::Color{255, 194, 82}
                                         : sf::Color{247, 76, 80});
    const sf::String indicatorLabel = walkActive ? "WALK"
                                      : (pedestrianState == PedestrianState::Clearance
                                             ? "CLEAR"
                                             : "WAIT");
    const std::array<sf::Vector2f, 4> positions{{
        {CenterX - 21.0F, CenterY - RoadHalfWidth - 53.0F},
        {CenterX - 21.0F, CenterY + RoadHalfWidth + 21.0F},
        {CenterX - RoadHalfWidth - 53.0F, CenterY - 21.0F},
        {CenterX + RoadHalfWidth + 21.0F, CenterY - 21.0F}}};
    for (const auto& position : positions) {
        sf::RectangleShape caseShape({42.0F, 24.0F});
        caseShape.setPosition(position);
        caseShape.setFillColor(sf::Color{16, 22, 28});
        caseShape.setOutlineThickness(1.0F);
        caseShape.setOutlineColor(sf::Color{83, 96, 108});
        window_.draw(caseShape);
        sf::CircleShape indicator(6.0F);
        indicator.setPosition({position.x + 7.0F, position.y + 6.0F});
        indicator.setFillColor(activeColor);
        window_.draw(indicator);
        drawText(indicatorLabel, 8,
                 {position.x + 18.0F, position.y + 6.0F}, sf::Color{235, 239, 241});
    }
}

void Application::drawSignalHead(sf::Vector2f position, SignalState state) {
    sf::RectangleShape housing({34.0F, 91.0F});
    housing.setPosition(position);
    housing.setFillColor(sf::Color{15, 19, 25});
    housing.setOutlineThickness(2.0F);
    housing.setOutlineColor(sf::Color{88, 101, 113});
    window_.draw(housing);

    const sf::Color off{64, 73, 79};
    const std::array<sf::Color, 3> colors{
        state == SignalState::Red ? sf::Color{247, 76, 80} : off,
        state == SignalState::Yellow ? sf::Color{255, 194, 82} : off,
        state == SignalState::Green ? sf::Color{56, 205, 146} : off};
    for (std::size_t i = 0; i < colors.size(); ++i) {
        sf::CircleShape lamp(9.0F);
        lamp.setPosition({position.x + 8.0F, position.y + 7.0F + static_cast<float>(i) * 28.0F});
        lamp.setFillColor(colors[i]);
        window_.draw(lamp);
    }
}

void Application::drawVehicles() {
    const auto& intersection = simulation_.intersection();
    for (Direction direction : AllDirections) {
        const auto& currentLane = intersection.lane(direction);
        for (VehicleId id : currentLane.waitingSnapshot()) {
            if (const Vehicle* vehicle = simulation_.findVehicle(id)) {
                drawVehicle(*vehicle);
            }
        }
        for (VehicleId id : currentLane.activeVehicles()) {
            if (const Vehicle* vehicle = simulation_.findVehicle(id)) {
                drawVehicle(*vehicle);
            }
        }
    }
}

void Application::drawVehicle(const Vehicle& vehicle) {
    const Direction direction = vehicle.approach();
    const bool vertical = direction == Direction::North || direction == Direction::South;
    const sf::Vector2f size = vertical ? sf::Vector2f{27.0F, 40.0F}
                                       : sf::Vector2f{40.0F, 27.0F};
    sf::Vector2f center;
    switch (direction) {
    case Direction::North: center = {CenterX - 62.0F, vehicle.progress()}; break;
    case Direction::South: center = {CenterX + 62.0F, WindowHeight - vehicle.progress()}; break;
    case Direction::West: center = {vehicle.progress(), CenterY + 62.0F}; break;
    case Direction::East: center = {FieldWidth - vehicle.progress(), CenterY - 62.0F}; break;
    }

    const bool emergency = vehicle.kind() == VehicleKind::Emergency;
    constexpr std::array<sf::Color, 6> palette{
        sf::Color{80, 173, 225}, sf::Color{240, 174, 76}, sf::Color{172, 139, 226},
        sf::Color{77, 195, 168}, sf::Color{223, 119, 130}, sf::Color{217, 207, 139}};
    sf::RectangleShape body(size);
    body.setOrigin(size * 0.5F);
    body.setPosition(center);
    body.setFillColor(emergency ? sf::Color{218, 70, 77} : palette[vehicle.id() % palette.size()]);
    body.setOutlineThickness(1.0F);
    body.setOutlineColor(sf::Color{230, 239, 245});
    window_.draw(body);

    const sf::Vector2f glassSize = vertical ? sf::Vector2f{18.0F, 11.0F}
                                            : sf::Vector2f{11.0F, 18.0F};
    sf::RectangleShape glass(glassSize);
    glass.setOrigin(glassSize * 0.5F);
    glass.setPosition(center + (vertical ? sf::Vector2f{0.0F, -5.0F}
                                         : sf::Vector2f{-5.0F, 0.0F}));
    glass.setFillColor(sf::Color{193, 225, 235});
    window_.draw(glass);

    if (emergency) {
        sf::RectangleShape beacon(vertical ? sf::Vector2f{17.0F, 5.0F}
                                           : sf::Vector2f{5.0F, 17.0F});
        beacon.setOrigin(beacon.getSize() * 0.5F);
        beacon.setPosition(center);
        beacon.setFillColor(sf::Color{255, 231, 126});
        window_.draw(beacon);
    }
}

void Application::drawText(const sf::String& value, unsigned int size, sf::Vector2f position,
                           sf::Color color) {
    if (!fontLoaded_) {
        return;
    }
    sf::Text text(font_, value, size);
    text.setPosition(position);
    text.setFillColor(color);
    window_.draw(text);
}

void Application::drawPanel() {
    sf::RectangleShape panel({370.0F, static_cast<float>(WindowHeight)});
    panel.setPosition({FieldWidth, 0.0F});
    panel.setFillColor(Panel);
    window_.draw(panel);

    drawText("TRAFFIC CONTROL", 14, {944.0F, 24.0F}, sf::Color{111, 210, 177});
    drawText("Four-way intersection", 25, {944.0F, 52.0F});
    drawText(sf::String(std::string(toString(simulation_.mode())) + " CONTROL"), 15,
             {944.0F, 91.0F}, sf::Color{160, 185, 203});

    sf::RectangleShape statusCard({322.0F, 76.0F});
    statusCard.setPosition({934.0F, 117.0F});
    statusCard.setFillColor(sf::Color{31, 44, 57});
    statusCard.setOutlineThickness(1.0F);
    statusCard.setOutlineColor(sf::Color{54, 72, 88});
    window_.draw(statusCard);
    drawText("SIGNAL PHASE", 11, {950.0F, 128.0F}, Muted);
    sf::String phaseLabel{"ALL RED • CLEARANCE"};
    sf::Color phaseColor{230, 91, 95};
    if (simulation_.intersection().pedestrians().state() == PedestrianState::Walk) {
        phaseLabel = "PEDESTRIAN WALK";
        phaseColor = sf::Color{91, 221, 162};
    } else if (simulation_.intersection().pedestrians().state() == PedestrianState::Clearance) {
        phaseLabel = "PEDESTRIAN CLEARANCE";
        phaseColor = sf::Color{255, 194, 82};
    } else if (simulation_.phase() == ControllerPhase::Yellow) {
        phaseLabel = sf::String(std::string(toString(simulation_.activeGroup())) + " • YELLOW");
        phaseColor = sf::Color{255, 194, 82};
    } else if (simulation_.phase() == ControllerPhase::Green) {
        phaseLabel = sf::String(std::string(toString(simulation_.activeGroup())) + " • GREEN");
        phaseColor = sf::Color{91, 221, 162};
    }
    drawText(phaseLabel, 16, {950.0F, 150.0F}, phaseColor);
    drawText("Remaining", 11, {950.0F, 172.0F}, Muted);
    drawText(std::to_string(simulation_.phaseRemaining()).substr(0, 4) + " s", 12,
             {1158.0F, 172.0F}, Muted);

    drawButtons();
    drawText(statusMessage_, 12, {944.0F, 438.0F}, Muted);

    sf::RectangleShape divider({322.0F, 1.0F});
    divider.setPosition({934.0F, 466.0F});
    divider.setFillColor(sf::Color{54, 68, 81});
    window_.draw(divider);
    drawText("APPROACH QUEUES  /  DENSITY", 12, {944.0F, 480.0F}, Muted);
    const std::array<sf::String, 4> directions{"North", "South", "East", "West"};
    for (std::size_t i = 0; i < directions.size(); ++i) {
        const auto direction = AllDirections[i];
        const float rowY = 508.0F + static_cast<float>(i) * 31.0F;
        const float density = simulation_.statistics().density(direction, simulation_.intersection());
        drawText(directions[i], 13, {944.0F, rowY});
        sf::RectangleShape barBackground({118.0F, 8.0F});
        barBackground.setPosition({1020.0F, rowY + 7.0F});
        barBackground.setFillColor(sf::Color{49, 63, 76});
        window_.draw(barBackground);
        sf::RectangleShape bar({118.0F * density, 8.0F});
        bar.setPosition({1020.0F, rowY + 7.0F});
        bar.setFillColor(density > 0.7F ? sf::Color{238, 130, 79} : sf::Color{66, 191, 156});
        window_.draw(bar);
        drawText(std::to_string(simulation_.intersection().lane(direction).size()) + "  /  " +
                     std::to_string(static_cast<int>(density * 100.0F)) + "%",
                 11, {1150.0F, rowY}, Muted);
    }

    divider.setPosition({934.0F, 641.0F});
    window_.draw(divider);
    drawText("LIVE STATISTICS", 12, {944.0F, 655.0F}, Muted);
    drawText("Generated  " + std::to_string(simulation_.totalGenerated()), 13,
             {944.0F, 680.0F});
    drawText("Passed  " + std::to_string(simulation_.totalPassed()), 13,
             {1100.0F, 680.0F});
    drawText("Avg wait  " + std::to_string(simulation_.averageWaitSeconds()).substr(0, 4) + " s", 13,
             {944.0F, 705.0F}, Muted);
    drawText("Max queue  " + std::to_string(simulation_.statistics().maximumTotalQueue()), 13,
             {1100.0F, 705.0F}, Muted);
    drawText("Emergency  " + std::to_string(simulation_.statistics().emergenciesServed()) + "/" +
                 std::to_string(simulation_.statistics().emergencyRequests()),
             12, {944.0F, 730.0F}, Muted);
    drawText("Pedestrian  " + std::to_string(simulation_.statistics().pedestrianCrossingsServed()) +
                 "/" + std::to_string(simulation_.statistics().pedestrianRequests()),
             12, {1100.0F, 730.0F}, Muted);
    const sf::String runState = !simulation_.started() ? "READY" :
                                (simulation_.paused() ? "PAUSED" : "RUNNING");
    drawText(runState + "  •  " + std::to_string(static_cast<int>(simulation_.elapsedSeconds())) + " s",
             12, {944.0F, 755.0F}, sf::Color{111, 210, 177});
    drawText("MTS-222  |  C++17  |  SFML 3.1", 10, {1116.0F, 757.0F}, Muted);
}

void Application::drawButtons() {
    for (const auto& button : buttons_) {
        sf::Color fill{38, 53, 66};
        sf::Color edge{68, 90, 107};
        if (button.action == ButtonAction::Start || button.action == ButtonAction::Resume) {
            fill = sf::Color{34, 93, 79};
            edge = sf::Color{66, 181, 145};
        } else if (button.action == ButtonAction::Emergency) {
            fill = sf::Color{100, 48, 55};
            edge = sf::Color{205, 88, 98};
        } else if (button.action == ButtonAction::Pedestrian) {
            fill = sf::Color{46, 71, 86};
        } else if ((button.action == ButtonAction::FixedMode &&
                    simulation_.mode() == ControlMode::FixedTime) ||
                   (button.action == ButtonAction::AdaptiveMode &&
                    simulation_.mode() == ControlMode::Adaptive)) {
            fill = sf::Color{46, 92, 85};
            edge = sf::Color{80, 201, 156};
        }
        sf::RectangleShape shape(button.size);
        shape.setPosition(button.position);
        shape.setFillColor(fill);
        shape.setOutlineThickness(1.0F);
        shape.setOutlineColor(edge);
        window_.draw(shape);
        drawText(button.label, 12,
                 {button.position.x + 10.0F, button.position.y + 10.0F},
                 sf::Color{235, 241, 244});
    }
}

void Application::handleClick(sf::Vector2i position) {
    const sf::Vector2f point{static_cast<float>(position.x), static_cast<float>(position.y)};
    for (const auto& button : buttons_) {
        if (!sf::FloatRect{button.position, button.size}.contains(point)) {
            continue;
        }
        switch (button.action) {
        case ButtonAction::Start:
            simulation_.start();
            statusMessage_ = "Simulation started.";
            break;
        case ButtonAction::Pause:
            simulation_.pause();
            statusMessage_ = "Simulation paused.";
            break;
        case ButtonAction::Resume:
            simulation_.resume();
            statusMessage_ = "Simulation resumed.";
            break;
        case ButtonAction::Reset:
            simulation_.reset();
            statusMessage_ = "Simulation reset.";
            break;
        case ButtonAction::FixedMode: {
            const bool queued = simulation_.running() &&
                                simulation_.mode() != ControlMode::FixedTime;
            simulation_.setMode(ControlMode::FixedTime);
            statusMessage_ = queued ? "Fixed-time mode queued for safe clearance."
                                    : "Fixed-time control selected.";
            break;
        }
        case ButtonAction::AdaptiveMode: {
            const bool queued = simulation_.running() &&
                                simulation_.mode() != ControlMode::Adaptive;
            simulation_.setMode(ControlMode::Adaptive);
            statusMessage_ = queued ? "Adaptive mode queued for safe clearance."
                                    : "Adaptive control selected.";
            break;
        }
        case ButtonAction::Emergency:
            statusMessage_ = simulation_.generateEmergency() == 0
                                 ? "No room for an emergency vehicle."
                                 : "Emergency vehicle request queued.";
            break;
        case ButtonAction::Pedestrian:
            simulation_.requestPedestrianCrossing();
            statusMessage_ = "Protected crossing request queued.";
            break;
        case ButtonAction::Export: {
            const auto path = std::filesystem::current_path() / "data" / "traffic_statistics.csv";
            statusMessage_ = simulation_.exportSummary(path)
                                 ? sf::String("Statistics exported to data/traffic_statistics.csv")
                                 : sf::String("CSV export failed; check the data folder.");
            break;
        }
        }
        return;
    }
}
