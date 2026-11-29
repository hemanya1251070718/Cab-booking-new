#include "Driver.h"
#include "Exceptions.h"
#include <iostream>
#include <iomanip>
#include <sstream>

Driver::Driver()
    : Person(), licenseNumber("UNVERIFIED"), isAvailable(false),
      currentLocation("Unknown"), totalEarnings(0.0), rating(5.0), assignedCabID(""),
      latitude(18.5204), longitude(73.8567), pingLatencyMs(25), sosFlag(false), sosReason("") {}

Driver::Driver(std::string pId, std::string pName, std::string pPhone, std::string pEmail, 
               std::string pLicense, std::string pLocation, std::string pCabID, double pRating)
    : Person(pId, pName, pPhone, pEmail), licenseNumber(pLicense), isAvailable(true),
      currentLocation(pLocation), totalEarnings(0.0), rating(pRating), assignedCabID(pCabID),
      latitude(18.5204), longitude(73.8567), pingLatencyMs(18), sosFlag(false), sosReason("") {
    if (pLicense.empty()) {
        throw InvalidInputException("License", "Driver license number cannot be empty.");
    }
}

void Driver::displayProfile() const {
    std::cout << "\n=========================================\n";
    std::cout << "           DRIVER PROFILE                \n";
    std::cout << "=========================================\n";
    std::cout << " Driver ID:      " << id << "\n";
    std::cout << " Name:           " << name << "\n";
    std::cout << " Phone:          " << phone << "\n";
    std::cout << " License No:     " << licenseNumber << "\n";
    std::cout << " Location:       " << currentLocation << "\n";
    std::cout << " Cab Assigned:   " << (assignedCabID.empty() ? "None" : assignedCabID) << "\n";
    std::cout << " Status:         " << (isAvailable ? "Available" : "On Trip") << "\n";
    std::cout << " Rating:         " << rating << " / 5.0\n";
    std::cout << " Earnings:      Rs " << std::fixed << std::setprecision(2) << totalEarnings << "\n";
    std::cout << "=========================================\n";
}

std::string Driver::getLicenseNumber() const { return licenseNumber; }
bool Driver::getAvailability() const { return isAvailable; }
void Driver::setAvailability(bool available) { isAvailable = available; }

std::string Driver::getCurrentLocation() const { return currentLocation; }
void Driver::setCurrentLocation(const std::string& location) { currentLocation = location; }

double Driver::getTotalEarnings() const { return totalEarnings; }
void Driver::addEarnings(double amount) {
    if (amount < 0.0) {
        throw InvalidInputException("Earnings", "Earnings added cannot be negative.");
    }
    totalEarnings += amount;
}

double Driver::getRating() const { return rating; }
void Driver::updateRating(double newRating) {
    if (newRating < 1.0 || newRating > 5.0) {
        throw InvalidInputException("Rating", "Rating must be between 1.0 and 5.0");
    }
    rating = (rating + newRating) / 2.0;
}

std::string Driver::getAssignedCabID() const { return assignedCabID; }
void Driver::setAssignedCabID(const std::string& cabID) { assignedCabID = cabID; }

void Driver::addCompletedTrip(const std::string& tripID) {
    completedTripIDs.push_back(tripID);
}

const std::vector<std::string>& Driver::getCompletedTripIDs() const {
    return completedTripIDs;
}

// --- ITelemetryBeacon Implementation (Multiple Inheritance) ---
void Driver::updateTelemetry(double lat, double lon, int pingMs) {
    this->latitude = lat;
    this->longitude = lon;
    this->pingLatencyMs = pingMs;
}

std::string Driver::getTelemetrySummary() const {
    std::ostringstream ss;
    ss << "GPS(" << std::fixed << std::setprecision(4) << latitude << ", " << longitude
       << ") | Ping: " << pingLatencyMs << "ms | SOS: " << (sosFlag ? "ACTIVE" : "CLEAR");
    return ss.str();
}

void Driver::triggerSOS(const std::string& reason) {
    this->sosFlag = true;
    this->sosReason = reason;
    this->isAvailable = false; // Automatically pull driver offline during SOS
}

void Driver::clearSOS() {
    this->sosFlag = false;
    this->sosReason = "";
}

bool Driver::isSOSActive() const {
    return sosFlag;
}

double Driver::getLatitude() const { return latitude; }
double Driver::getLongitude() const { return longitude; }
int Driver::getPingLatency() const { return pingLatencyMs; }
std::string Driver::getSOSReason() const { return sosReason; }

std::ostream& operator<<(std::ostream& os, const Driver& driver) {
    os << "[Driver: " << driver.id << " | " << driver.name
       << " | Cab: " << (driver.assignedCabID.empty() ? "None" : driver.assignedCabID)
       << " | " << (driver.isAvailable ? "Available" : "On Trip")
       << " | Earnings: Rs " << std::fixed << std::setprecision(2) << driver.totalEarnings << "]";
    return os;
}
