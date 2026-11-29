#ifndef TRIP_H
#define TRIP_H

#include "RideSecurityPass.h"
#include <string>
#include <iostream>

// ============================================================================
// OOP Concepts Demonstrated:
// - Unit 2: Composition (Classes as Objects: RideSecurityPass inside Trip),
//           static tracking, friend functions.
// - Unit 3: Copy Constructor delegation, Constructor Overloading.
// - Unit 4: Operator Overloading (operator<<, operator+, operator==).
// - State Machine: Multi-stage ride lifecycle status transitions.
// ============================================================================

enum class TripStatus {
    SCHEDULED = 0,
    IN_PROGRESS = 1,
    COMPLETED = 2,
    CANCELLED = 3,
    REQUESTED = 4,
    DRIVER_ASSIGNED = 5,
    DRIVER_ARRIVING = 6,
    SOS_ALERT = 7
};

class Trip {
private:
    std::string tripID;
    std::string customerID;
    std::string customerName;
    std::string driverID;
    std::string driverName;
    std::string cabType;
    std::string cabPlate;
    std::string pickupLocation;
    std::string dropLocation;
    double distanceKm;
    double fare;
    double surgeMultiplier;
    bool isCarpool;
    TripStatus status;
    std::string timestamp;
    RideSecurityPass securityPass; // Class as Object (Unit 2) + Deep Copy (Unit 3)

public:
    Trip(std::string pTripID, std::string pCustID, std::string pCustName,
         std::string pDriverID, std::string pDriverName, std::string pCabType,
         std::string pCabPlate, std::string pPickup, std::string pDrop,
         double pDistance, double pFare, TripStatus pStatus = TripStatus::COMPLETED,
         std::string pTimestamp = "", double pSurgeMultiplier = 1.0, bool pIsCarpool = false);

    // Getters
    std::string getTripID() const;
    std::string getCustomerID() const;
    std::string getCustomerName() const;
    std::string getDriverID() const;
    std::string getDriverName() const;
    std::string getCabType() const;
    std::string getCabPlate() const;
    std::string getPickupLocation() const;
    std::string getDropLocation() const;
    double getDistanceKm() const;
    double getFare() const;
    double getSurgeMultiplier() const;
    bool getIsCarpool() const;
    TripStatus getStatus() const;
    std::string getStatusString() const;
    std::string getTimestamp() const;
    const RideSecurityPass& getSecurityPass() const;

    void setStatus(TripStatus newStatus);
    void transitionTo(TripStatus nextStatus); // State-machine guarded transition

    // Operator Overloading (Compile-Time Polymorphism - Unit 4)
    bool operator==(const Trip& other) const;
    friend double operator+(const Trip& lhs, const Trip& rhs);
    friend std::ostream& operator<<(std::ostream& os, const Trip& trip);
};

#endif // TRIP_H
