#include "ElectricCab.h"
#include <iostream>
#include <iomanip>
#include <algorithm>

ElectricCab::ElectricCab(std::string pId, std::string pModel, std::string pPlate, int pBattery)
    : Cab(pId, pModel, pPlate, 40.0, 9.5, 4), batteryPercent(pBattery) {}

double ElectricCab::calculateFare(double distanceKm) const {
    // Green EV fare: Rs 40 base + Rs 9.5/km (Eco tariff)
    return baseFare + (ratePerKm * distanceKm);
}

std::string ElectricCab::getCabType() const {
    return "EV (Zero Emission)";
}

void ElectricCab::displayCabDetails() const {
    std::cout << "  [EV CAB]   ID: " << cabID << " | Model: " << model
              << " | Plate: " << plateNumber << " | Battery: " << batteryPercent << "%"
              << " | Base: Rs " << baseFare << " + Rs " << ratePerKm << "/km"
              << " | Status: " << (isBooked ? "Booked" : "Available") << "\n";
}

int ElectricCab::getBatteryPercent() const { return batteryPercent; }
void ElectricCab::rechargeBattery(int percent) {
    batteryPercent = std::min(100, batteryPercent + percent);
}
