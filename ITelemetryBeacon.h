#ifndef ITELEMETRYBEACON_H
#define ITELEMETRYBEACON_H

#include <string>

// ============================================================================
// OOP Pillar Demonstrated: INTERFACE SEGREGATION & MULTIPLE INHERITANCE
// - Pure abstract interface representing GPS telemetry & safety SOS beacon.
// - Designed for Multiple Inheritance alongside Person (Driver : Person, ITelemetryBeacon).
// ============================================================================

class ITelemetryBeacon {
public:
    virtual ~ITelemetryBeacon() = default;

    virtual void updateTelemetry(double lat, double lon, int pingMs) = 0;
    virtual std::string getTelemetrySummary() const = 0;
    virtual void triggerSOS(const std::string& reason) = 0;
    virtual void clearSOS() = 0;
    virtual bool isSOSActive() const = 0;
};

#endif // ITELEMETRYBEACON_H
