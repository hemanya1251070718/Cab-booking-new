#ifndef VOICE_NAVIGATION_ENGINE_H
#define VOICE_NAVIGATION_ENGINE_H

#include <string>
#include <vector>
#include <memory>
#include <stdexcept>

// ============================================================================
// OOP Concepts Demonstrated:
// - Unit 4: Polymorphic Class Hierarchy (NavigationManeuver -> TurnManeuver,
//           DepartureManeuver, TrafficAlertManeuver, ArrivalManeuver)
// - Unit 6: Custom Exception Handling (NavigationRouteException)
// - Unit 3: Virtual Destructors & Constructor Initialization Lists
// ============================================================================

class NavigationRouteException : public std::runtime_error {
public:
    explicit NavigationRouteException(const std::string& msg)
        : std::runtime_error("Navigation Error: " + msg) {}
};

class NavigationManeuver {
protected:
    std::string instructionText;
    std::string roadName;
    double distanceMeters;

public:
    NavigationManeuver(const std::string& text, const std::string& road, double distM)
        : instructionText(text), roadName(road), distanceMeters(distM) {}

    virtual ~NavigationManeuver() {}

    virtual std::string getManeuverType() const = 0;
    virtual std::string getSpokenPrompt() const = 0;
    virtual std::string getIcon() const = 0;

    std::string getRoadName() const { return roadName; }
    double getDistanceMeters() const { return distanceMeters; }
};

class DepartureManeuver : public NavigationManeuver {
public:
    DepartureManeuver(const std::string& pickup, const std::string& drop)
        : NavigationManeuver("Starting navigation from " + pickup + " towards " + drop, pickup, 0.0) {}

    std::string getManeuverType() const override { return "DEPART"; }
    std::string getIcon() const override { return "🚀"; }
    std::string getSpokenPrompt() const override {
        return instructionText + ". Please ensure seatbelts are fastened. Drive safely.";
    }
};

class TurnManeuver : public NavigationManeuver {
private:
    std::string direction;

public:
    TurnManeuver(const std::string& dir, const std::string& road, double distM)
        : NavigationManeuver("Turn " + dir + " onto " + road, road, distM), direction(dir) {}

    std::string getManeuverType() const override { return "TURN_" + direction; }
    std::string getIcon() const override {
        if (direction == "LEFT") return "⬅️";
        if (direction == "RIGHT") return "➡️";
        return "⬆️";
    }
    std::string getSpokenPrompt() const override {
        int distInt = static_cast<int>(distanceMeters);
        return "In " + std::to_string(distInt) + " meters, turn " + direction + " onto " + roadName + ".";
    }
};

class TrafficAlertManeuver : public NavigationManeuver {
private:
    int etaMinutes;

public:
    TrafficAlertManeuver(const std::string& zone, int etaMin, double distM)
        : NavigationManeuver("Traffic flow update near " + zone, zone, distM), etaMinutes(etaMin) {}

    std::string getManeuverType() const override { return "TRAFFIC"; }
    std::string getIcon() const override { return "🚦"; }
    std::string getSpokenPrompt() const override {
        return "Route update ahead near " + roadName + ". Current estimated arrival in " + std::to_string(etaMinutes) + " minutes.";
    }
};

class ArrivalManeuver : public NavigationManeuver {
public:
    explicit ArrivalManeuver(const std::string& drop)
        : NavigationManeuver("You have arrived at " + drop, drop, 0.0) {}

    std::string getManeuverType() const override { return "ARRIVE"; }
    std::string getIcon() const override { return "🏁"; }
    std::string getSpokenPrompt() const override {
        return "You have arrived at your destination: " + roadName + ". Thank you for riding with CabExpress Pune.";
    }
};

class VoiceNavigationEngine {
public:
    static std::vector<std::unique_ptr<NavigationManeuver>> buildManeuverSequence(
        const std::string& pickup,
        const std::string& drop,
        double totalDistanceKm,
        const std::string& routeTag = "FASTEST");
};

#endif // VOICE_NAVIGATION_ENGINE_H
