#ifndef SURGEPRICINGSTRATEGY_H
#define SURGEPRICINGSTRATEGY_H

#include <string>
#include <memory>

// ============================================================================
// DESIGN PATTERN: STRATEGY PATTERN (Unit 4 Runtime Polymorphism & Unit 6 OCP)
// - Abstract Interface ISurgeStrategy defines interchangeable fare-scaling
//   algorithms (Standard, HighDemand, Weather, EcoDiscount) without modifying
//   BookingManager or Cab::calculateFare().
// ============================================================================

class ISurgeStrategy {
public:
    virtual ~ISurgeStrategy() = default;
    virtual double computeMultiplier(int availableDrivers, int totalDrivers, double distanceKm) const = 0;
    virtual std::string getStrategyName() const = 0;
    virtual std::string getReason() const = 0;
};

class StandardPricingStrategy : public ISurgeStrategy {
public:
    double computeMultiplier(int availableDrivers, int totalDrivers, double distanceKm) const override;
    std::string getStrategyName() const override { return "Standard Base Tariff"; }
    std::string getReason() const override { return "Normal fleet supply & clear road conditions"; }
};

class PeakDemandSurgeStrategy : public ISurgeStrategy {
public:
    double computeMultiplier(int availableDrivers, int totalDrivers, double distanceKm) const override;
    std::string getStrategyName() const override { return "Dynamic Supply-Demand Surge"; }
    std::string getReason() const override { return "High rider demand relative to available cabs"; }
};

class WeatherSurgeStrategy : public ISurgeStrategy {
private:
    double severityFactor;
public:
    explicit WeatherSurgeStrategy(double factor = 1.35);
    double computeMultiplier(int availableDrivers, int totalDrivers, double distanceKm) const override;
    std::string getStrategyName() const override { return "Monsoon / Weather Surge"; }
    std::string getReason() const override { return "Adverse weather dispatch safety incentive"; }
};

class EcoCarpoolStrategy : public ISurgeStrategy {
public:
    double computeMultiplier(int availableDrivers, int totalDrivers, double distanceKm) const override;
    std::string getStrategyName() const override { return "Smart Carpool / Eco Split"; }
    std::string getReason() const override { return "35% shared-ride savings applied"; }
};

#endif // SURGEPRICINGSTRATEGY_H
