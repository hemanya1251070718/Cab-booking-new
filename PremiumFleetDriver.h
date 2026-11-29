#ifndef PREMIUMFLEETDRIVER_H
#define PREMIUMFLEETDRIVER_H

#include "Driver.h"

// ============================================================================
// OOP Pillar Demonstrated: MULTILEVEL INHERITANCE & POLYMORPHISM
// Hierarchy: Person -> Driver -> PremiumFleetDriver
// - Demonstrates derived class constructor chaining (initialization list).
// - Overrides addEarnings() to apply a 15% VIP Concierge Performance Bonus.
// - Overrides getRole() and displayProfile().
// ============================================================================

class PremiumFleetDriver : public Driver {
private:
    std::string vipBadgeCode;
    double conciergeBonusMultiplier;

public:
    PremiumFleetDriver(std::string pId, std::string pName, std::string pPhone, std::string pEmail,
                       std::string pLicense, std::string pLocation, std::string pCabID,
                       double pRating = 5.0, std::string pVipBadge = "PLATINUM-VIP", double pBonus = 1.15);

    virtual ~PremiumFleetDriver() = default;

    // Method Overriding (Runtime Polymorphism)
    void displayProfile() const override;
    std::string getRole() const override { return "PremiumFleetDriver"; }
    void addEarnings(double amount) override;

    std::string getVipBadgeCode() const;
    double getBonusMultiplier() const;
};

#endif // PREMIUMFLEETDRIVER_H
