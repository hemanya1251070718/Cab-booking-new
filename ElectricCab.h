#ifndef ELECTRICCAB_H
#define ELECTRICCAB_H

#include "Cab.h"

// ============================================================================
// OOP Pillar Demonstrated: OPEN/CLOSED PRINCIPLE (OCP) & POLYMORPHISM
// - Added zero-emission EV Cab without modifying any existing Mini/Sedan/SUV logic.
// - Lower per-km eco tariff + green carbon-offset discount.
// ============================================================================

class ElectricCab : public Cab {
private:
    int batteryPercent;

public:
    ElectricCab(std::string pId, std::string pModel, std::string pPlate, int pBattery = 95);

    double calculateFare(double distanceKm) const override;
    std::string getCabType() const override;
    void displayCabDetails() const override;

    int getBatteryPercent() const;
    void rechargeBattery(int percent);
};

#endif // ELECTRICCAB_H
