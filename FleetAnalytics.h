#ifndef FLEET_ANALYTICS_H
#define FLEET_ANALYTICS_H

#include "Trip.h"
#include "Driver.h"
#include "Cab.h"
#include <vector>
#include <map>
#include <string>
#include <memory>
#include <numeric>
#include <algorithm>
#include <cmath>

// ============================================================================
// OOP Concepts Demonstrated:
// - Unit 6: Class Templates (MetricAggregator<T>) & Generic Programming
// - Unit 6: STL Algorithms (std::accumulate, std::min_element, std::max_element)
//           & Lambda Expressions
// - Unit 2: Static Analytics Methods & Encapsulation
// ============================================================================

template <typename T>
class MetricAggregator {
private:
    std::vector<T> series;

public:
    MetricAggregator() {}
    explicit MetricAggregator(const std::vector<T>& data) : series(data) {}

    void addSample(const T& value) {
        series.push_back(value);
    }

    size_t getCount() const {
        return series.size();
    }

    double getSum() const {
        if (series.empty()) return 0.0;
        return std::accumulate(series.begin(), series.end(), 0.0,
            [](double acc, const T& val) { return acc + static_cast<double>(val); });
    }

    double getMean() const {
        if (series.empty()) return 0.0;
        return getSum() / static_cast<double>(series.size());
    }

    double getMin() const {
        if (series.empty()) return 0.0;
        return static_cast<double>(*std::min_element(series.begin(), series.end()));
    }

    double getMax() const {
        if (series.empty()) return 0.0;
        return static_cast<double>(*std::max_element(series.begin(), series.end()));
    }

    double getVariance() const {
        if (series.size() < 2) return 0.0;
        double mean = getMean();
        double sqSum = std::accumulate(series.begin(), series.end(), 0.0,
            [mean](double acc, const T& val) {
                double diff = static_cast<double>(val) - mean;
                return acc + diff * diff;
            });
        return sqSum / static_cast<double>(series.size());
    }

    double getStandardDeviation() const {
        return std::sqrt(getVariance());
    }
};

struct CategoryMetric {
    int tripCount = 0;
    double totalRevenue = 0.0;
    double totalDistance = 0.0;
};

struct FleetAnalyticsSnapshot {
    int totalTrips = 0;
    int completedTrips = 0;
    int cancelledTrips = 0;
    int activeTrips = 0;
    double completionRatePct = 0.0;
    double totalRevenue = 0.0;
    double averageFare = 0.0;
    double maxFare = 0.0;
    double fareStdDev = 0.0;
    double totalDistanceKm = 0.0;
    double averageDistanceKm = 0.0;
    int totalCabs = 0;
    int busyCabs = 0;
    double fleetUtilizationPct = 0.0;
    std::string topDriverName = "N/A";
    double topDriverEarnings = 0.0;
    std::map<std::string, CategoryMetric> categoryBreakdown;
};

class FleetAnalyticsEngine {
public:
    static FleetAnalyticsSnapshot computeSnapshot(
        const std::vector<Trip>& trips,
        const std::vector<std::shared_ptr<Driver>>& drivers,
        const std::vector<std::shared_ptr<Cab>>& cabs)
    {
        FleetAnalyticsSnapshot snap;
        MetricAggregator<double> fareAgg;
        MetricAggregator<double> distAgg;

        snap.totalTrips = static_cast<int>(trips.size());

        for (const auto& t : trips) {
            TripStatus st = t.getStatus();
            if (st == TripStatus::COMPLETED) {
                snap.completedTrips++;
                fareAgg.addSample(t.getFare());
                distAgg.addSample(t.getDistanceKm());

                std::string cat = t.getCabType();
                if (cat.empty()) cat = "Standard";
                snap.categoryBreakdown[cat].tripCount++;
                snap.categoryBreakdown[cat].totalRevenue += t.getFare();
                snap.categoryBreakdown[cat].totalDistance += t.getDistanceKm();
            } else if (st == TripStatus::CANCELLED) {
                snap.cancelledTrips++;
            } else {
                snap.activeTrips++;
                fareAgg.addSample(t.getFare());
                distAgg.addSample(t.getDistanceKm());
            }
        }

        if (snap.totalTrips > 0) {
            snap.completionRatePct = (static_cast<double>(snap.completedTrips) / snap.totalTrips) * 100.0;
        }

        snap.totalRevenue = fareAgg.getSum();
        snap.averageFare = fareAgg.getMean();
        snap.maxFare = fareAgg.getMax();
        snap.fareStdDev = fareAgg.getStandardDeviation();
        snap.totalDistanceKm = distAgg.getSum();
        snap.averageDistanceKm = distAgg.getMean();

        snap.totalCabs = static_cast<int>(cabs.size());
        for (const auto& c : cabs) {
            if (c->getIsBooked()) {
                snap.busyCabs++;
            }
        }
        if (snap.totalCabs > 0) {
            snap.fleetUtilizationPct = (static_cast<double>(snap.busyCabs) / snap.totalCabs) * 100.0;
        }

        if (!drivers.empty()) {
            auto bestIt = std::max_element(drivers.begin(), drivers.end(),
                [](const std::shared_ptr<Driver>& a, const std::shared_ptr<Driver>& b) {
                    return a->getTotalEarnings() < b->getTotalEarnings();
                });
            if (bestIt != drivers.end() && *bestIt) {
                snap.topDriverName = (*bestIt)->getName();
                snap.topDriverEarnings = (*bestIt)->getTotalEarnings();
            }
        }

        return snap;
    }
};

#endif // FLEET_ANALYTICS_H
