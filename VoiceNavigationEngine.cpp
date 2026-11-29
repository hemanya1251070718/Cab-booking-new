#include "VoiceNavigationEngine.h"
#include <cmath>

std::vector<std::unique_ptr<NavigationManeuver>> VoiceNavigationEngine::buildManeuverSequence(
    const std::string& pickup,
    const std::string& drop,
    double totalDistanceKm,
    const std::string& routeTag)
{
    if (pickup.empty() || drop.empty()) {
        throw NavigationRouteException("Pickup and Drop locations cannot be empty for voice synthesis.");
    }
    if (totalDistanceKm <= 0.0) {
        totalDistanceKm = 3.5;
    }

    std::vector<std::unique_ptr<NavigationManeuver>> sequence;
    double totalMeters = totalDistanceKm * 1000.0;
    int estMinutes = static_cast<int>(std::ceil(totalDistanceKm * 2.4));
    if (estMinutes < 4) estMinutes = 4;

    sequence.push_back(std::unique_ptr<NavigationManeuver>(
        new DepartureManeuver(pickup, drop)
    ));

    sequence.push_back(std::unique_ptr<NavigationManeuver>(
        new TurnManeuver("LEFT", "Main Arterial Connector Road", std::round(totalMeters * 0.15))
    ));

    sequence.push_back(std::unique_ptr<NavigationManeuver>(
        new TurnManeuver("STRAIGHT", "Pune Ring / Express Corridor (" + routeTag + ")", std::round(totalMeters * 0.45))
    ));

    sequence.push_back(std::unique_ptr<NavigationManeuver>(
        new TrafficAlertManeuver(drop + " Junction", std::max(2, estMinutes / 2), std::round(totalMeters * 0.70))
    ));

    sequence.push_back(std::unique_ptr<NavigationManeuver>(
        new TurnManeuver("RIGHT", drop + " Approach Lane", std::round(totalMeters * 0.90))
    ));

    sequence.push_back(std::unique_ptr<NavigationManeuver>(
        new ArrivalManeuver(drop)
    ));

    return sequence;
}
