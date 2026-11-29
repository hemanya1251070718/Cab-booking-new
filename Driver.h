#ifndef DRIVER_H
#define DRIVER_H

#include "Person.h"
#include "ITelemetryBeacon.h"
#include <vector>

// ============================================================================
// OOP Pillars Demonstrated: MULTIPLE INHERITANCE, ENCAPSULATION & POLYMORPHISM
// - Multiple Inheritance: Driver inherits from BOTH Person AND ITelemetryBeacon.
// - Manages driver status, assigned cab ID, location, earnings, and live GPS/SOS.
// ============================================================================

class Driver : public Person, public ITelemetryBeacon {
protected:
    std::string licenseNumber;
    bool isAvailable;
    std::string currentLocation;
    double totalEarnings;
    double rating;
    std::string assignedCabID;
    std::vector<std::string> completedTripIDs;

    // Live GPS & SOS Telemetry State (ITelemetryBeacon)
    double latitude;
    double longitude;
    int pingLatencyMs;
    bool sosFlag;
    std::string sosReason;

public:
    Driver();
    Driver(std::string pId, std::string pName, std::string pPhone, std::string pEmail, 
           std::string pLicense, std::string pLocation, std::string pCabID = "", double pRating = 5.0);

    virtual ~Driver() = default;

    // Override pure virtual functions from Person
    void displayProfile() const override;
    std::string getRole() const override { return "Driver"; }

    // Override pure virtual functions from ITelemetryBeacon (Multiple Inheritance)
    void updateTelemetry(double lat, double lon, int pingMs) override;
    std::string getTelemetrySummary() const override;
    void triggerSOS(const std::string& reason) override;
    void clearSOS() override;
    bool isSOSActive() const override;

    // --- Virtual Earnings Method (Overridden in Multilevel Derived Class) ---
    virtual void addEarnings(double amount);

    // --- Getters & Setters ---
    std::string getLicenseNumber() const;
    bool getAvailability() const;
    void setAvailability(bool available);

    std::string getCurrentLocation() const;
    void setCurrentLocation(const std::string& location);

    double getTotalEarnings() const;

    double getRating() const;
    void updateRating(double newRating);

    std::string getAssignedCabID() const;
    void setAssignedCabID(const std::string& cabID);

    double getLatitude() const;
    double getLongitude() const;
    int getPingLatency() const;
    std::string getSOSReason() const;

    void addCompletedTrip(const std::string& tripID);
    const std::vector<std::string>& getCompletedTripIDs() const;

    // Friend operator<<
    friend std::ostream& operator<<(std::ostream& os, const Driver& driver);
};

#endif // DRIVER_H
