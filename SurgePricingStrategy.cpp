#include "SurgePricingStrategy.h"
#include <algorithm>

double StandardPricingStrategy::computeMultiplier(int, int, double) const {
    return 1.0;
}

double PeakDemandSurgeStrategy::computeMultiplier(int availableDrivers, int totalDrivers, double) const {
    if (totalDrivers <= 0) return 1.5;
    double availabilityRatio = static_cast<double>(availableDrivers) / static_cast<double>(totalDrivers);
    if (availabilityRatio >= 0.7) return 1.0;   // Plenty of cabs -> no surge
    if (availabilityRatio >= 0.4) return 1.25;  // Moderate demand
    if (availabilityRatio >= 0.2) return 1.50;  // High demand
    return 1.85;                                // Critical peak demand
}

WeatherSurgeStrategy::WeatherSurgeStrategy(double factor)
    : severityFactor(std::max(1.0, std::min(2.5, factor))) {}

double WeatherSurgeStrategy::computeMultiplier(int, int, double) const {
    return severityFactor;
}

double EcoCarpoolStrategy::computeMultiplier(int, int, double) const {
    return 0.65; // 35% discount for shared carpooling
}
