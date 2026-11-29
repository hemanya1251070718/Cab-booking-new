#include "PremiumFleetDriver.h"
#include <iostream>
#include <iomanip>

PremiumFleetDriver::PremiumFleetDriver(std::string pId, std::string pName, std::string pPhone, std::string pEmail,
                                       std::string pLicense, std::string pLocation, std::string pCabID,
                                       double pRating, std::string pVipBadge, double pBonus)
    : Driver(pId, pName, pPhone, pEmail, pLicense, pLocation, pCabID, pRating),
      vipBadgeCode(pVipBadge), conciergeBonusMultiplier(pBonus) {}

void PremiumFleetDriver::displayProfile() const {
    Driver::displayProfile();
    std::cout << " [VIP TIER]      " << vipBadgeCode << " (Bonus Multiplier: "
              << std::fixed << std::setprecision(2) << conciergeBonusMultiplier << "x)\n";
    std::cout << " Telemetry:      " << getTelemetrySummary() << "\n";
    std::cout << "=========================================\n";
}

void PremiumFleetDriver::addEarnings(double amount) {
    // Apply VIP concierge bonus multiplier when crediting trip payout
    Driver::addEarnings(amount * conciergeBonusMultiplier);
}

std::string PremiumFleetDriver::getVipBadgeCode() const { return vipBadgeCode; }
double PremiumFleetDriver::getBonusMultiplier() const { return conciergeBonusMultiplier; }
