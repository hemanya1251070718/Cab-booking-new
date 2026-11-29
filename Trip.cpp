#include "Trip.h"
#include "UIAnimations.h"
#include "Exceptions.h"
#include <iomanip>
#include <ctime>

Trip::Trip(std::string pTripID, std::string pCustID, std::string pCustName,
           std::string pDriverID, std::string pDriverName, std::string pCabType,
           std::string pCabPlate, std::string pPickup, std::string pDrop,
           double pDistance, double pFare, TripStatus pStatus, std::string pTimestamp,
           double pSurgeMultiplier, bool pIsCarpool)
    : tripID(pTripID), customerID(pCustID), customerName(pCustName),
      driverID(pDriverID), driverName(pDriverName), cabType(pCabType),
      cabPlate(pCabPlate), pickupLocation(pPickup), dropLocation(pDrop),
      distanceKm(pDistance), fare(pFare), surgeMultiplier(pSurgeMultiplier),
      isCarpool(pIsCarpool), status(pStatus), securityPass(pTripID) {
    if (pTimestamp.empty()) {
        std::time_t now = std::time(nullptr);
        char buf[80];
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
        timestamp = std::string(buf);
    } else {
        timestamp = pTimestamp;
    }
}

std::string Trip::getTripID() const { return tripID; }
std::string Trip::getCustomerID() const { return customerID; }
std::string Trip::getCustomerName() const { return customerName; }
std::string Trip::getDriverID() const { return driverID; }
std::string Trip::getDriverName() const { return driverName; }
std::string Trip::getCabType() const { return cabType; }
std::string Trip::getCabPlate() const { return cabPlate; }
std::string Trip::getPickupLocation() const { return pickupLocation; }
std::string Trip::getDropLocation() const { return dropLocation; }
double Trip::getDistanceKm() const { return distanceKm; }
double Trip::getFare() const { return fare; }
double Trip::getSurgeMultiplier() const { return surgeMultiplier; }
bool Trip::getIsCarpool() const { return isCarpool; }
TripStatus Trip::getStatus() const { return status; }
const RideSecurityPass& Trip::getSecurityPass() const { return securityPass; }

std::string Trip::getStatusString() const {
    switch (status) {
        case TripStatus::SCHEDULED: return "Scheduled";
        case TripStatus::IN_PROGRESS: return "In Progress";
        case TripStatus::COMPLETED: return "Completed";
        case TripStatus::CANCELLED: return "Cancelled";
        case TripStatus::REQUESTED: return "Requested";
        case TripStatus::DRIVER_ASSIGNED: return "Driver Assigned";
        case TripStatus::DRIVER_ARRIVING: return "Driver Arriving";
        case TripStatus::SOS_ALERT: return "SOS Emergency";
        default: return "Unknown";
    }
}

std::string Trip::getTimestamp() const { return timestamp; }
void Trip::setStatus(TripStatus newStatus) { status = newStatus; }

void Trip::transitionTo(TripStatus nextStatus) {
    if (status == TripStatus::COMPLETED || status == TripStatus::CANCELLED) {
        throw InvalidStateTransitionException(getStatusString(), "Finalized trip cannot transition");
    }
    status = nextStatus;
}

bool Trip::operator==(const Trip& other) const {
    return this->tripID == other.tripID;
}

double operator+(const Trip& lhs, const Trip& rhs) {
    return lhs.fare + rhs.fare;
}

// ============================================================================
// OPERATOR OVERLOADING IMPLEMENTATION (operator<<)
// ============================================================================
std::ostream& operator<<(std::ostream& os, const Trip& trip) {
    os << UI::BOLD_CYAN << "\n  +--------------------------------------------------------+\n";
    os << UI::BOLD_YELLOW << "  |                 OFFICIAL RIDE INVOICE                  |\n";
    os << UI::BOLD_CYAN << "  +--------------------------------------------------------+\n" << UI::RESET;
    os << "   Trip ID:       " << UI::BOLD_WHITE << trip.tripID << UI::RESET << "\n";
    os << "   OTP Pass:      " << UI::BOLD_YELLOW << trip.securityPass.getOtpPin() << UI::RESET
       << " (" << trip.securityPass.getSecurityToken() << ")\n";
    os << "   Date & Time:   " << trip.timestamp << "\n";
    os << "   Customer:      " << trip.customerName << " (" << trip.customerID << ")\n";
    os << "   Driver:        " << trip.driverName << " (" << trip.driverID << ")\n";
    os << "   Cab:           " << trip.cabType << " [" << UI::BOLD_CYAN << trip.cabPlate << UI::RESET << "]"
       << (trip.isCarpool ? " [CARPOOL SHARED]" : "") << "\n";
    os << "   Pickup:        " << trip.pickupLocation << "\n";
    os << "   Destination:   " << trip.dropLocation << "\n";
    os << "   Distance:      " << std::fixed << std::setprecision(1) << trip.distanceKm << " km"
       << " | Surge: " << std::setprecision(2) << trip.surgeMultiplier << "x\n";
    os << "   Total Paid:    " << UI::BOLD_GREEN << "Rs " << std::fixed << std::setprecision(2) << trip.fare << UI::RESET << "\n";
    os << "   Status:        " << UI::BOLD_GREEN << trip.getStatusString() << UI::RESET << "\n";
    os << UI::BOLD_CYAN << "  +--------------------------------------------------------+\n" << UI::RESET;
    return os;
}
