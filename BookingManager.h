#ifndef BOOKINGMANAGER_H
#define BOOKINGMANAGER_H

#include "Customer.h"
#include "Driver.h"
#include "PremiumFleetDriver.h"
#include "Cab.h"
#include "Trip.h"
#include "CabFactory.h"
#include "SurgePricingStrategy.h"
#include "AuditLedger.h"
#include "FleetTemplates.h"
#include <vector>
#include <memory>
#include <map>
#include <string>
#include <mutex>

// ============================================================================
// DESIGN PATTERN: SINGLETON, STRATEGY & THREAD-SAFE FLEET ORCHESTRATOR
// - Singleton: Ensures exactly ONE instance of BookingManager manages fleet.
// - Strategy Pattern: Injects ISurgeStrategy dynamically for live surge pricing.
// - Static Telemetry: Tracks total system revenue generated across all rides.
// - Concurrency: Mutex protection for multi-threaded Winsock requests.
// ============================================================================

class BookingManager {
private:
    std::vector<std::shared_ptr<Customer>> customers;
    std::vector<std::shared_ptr<Driver>> drivers;
    std::vector<std::shared_ptr<Cab>> cabs;
    std::vector<Trip> trips;

    std::shared_ptr<ISurgeStrategy> activeSurgeStrategy;
    std::string surgeModeName;
    AuditLedger auditLedger;
    CircularAuditBuffer<std::string, 50> liveTelemetryBuffer;
    mutable std::mutex managerMutex;

    // Static Data Members (Unit 2)
    static BookingManager* instance;
    static double totalSystemRevenue;

    // Private Constructor & Destructor for Singleton
    BookingManager();
    ~BookingManager();

    // Prevent Copying
    BookingManager(const BookingManager&) = delete;
    BookingManager& operator=(const BookingManager&) = delete;

public:
    // Singleton Accessor & Static Telemetry
    static BookingManager* getInstance();
    static double getTotalSystemRevenue();

    // Setup Default Data if files don't exist
    void initializeDefaultData();
    void ensureAdvancedFleet();

    // Data Persistence (CSV File Handling)
    void saveData();
    void loadData();

    // Customer Operations
    std::shared_ptr<Customer> registerCustomer(const std::string& name, const std::string& phone, const std::string& email, double initialWallet);
    std::shared_ptr<Customer> loginCustomer(const std::string& customerID);
    std::shared_ptr<Customer> findCustomerByPhone(const std::string& phone);
    const std::vector<std::shared_ptr<Customer>>& getAllCustomers() const;

    // Driver & Cab Fleet Operations
    std::shared_ptr<Driver> registerDriver(const std::string& name, const std::string& phone, const std::string& email,
                                           const std::string& license, const std::string& model, const std::string& plate,
                                           const std::string& category, const std::string& location = "Pune City Center");
    void addDriver(std::shared_ptr<Driver> driver);
    void addCab(std::shared_ptr<Cab> cab);
    const std::vector<std::shared_ptr<Driver>>& getAllDrivers() const;
    const std::vector<std::shared_ptr<Cab>>& getAllCabs() const;
    std::shared_ptr<Cab> findCabByID(const std::string& cabID);
    std::shared_ptr<Driver> findDriverByID(const std::string& driverID);
    std::shared_ptr<Driver> findAvailableDriverForCabType(const std::string& cabTypeCategory);

    // Surge Pricing Strategy (Strategy Pattern - OCP)
    void setSurgeStrategy(const std::string& mode);
    double getCurrentSurgeMultiplier(bool isCarpool = false) const;
    std::string getSurgeStrategyName() const;
    std::string getSurgeReason() const;

    // Booking Core Workflow & Lifecycle Transitions
    double estimateFare(const std::string& cabTypeCategory, double distanceKm, bool isCarpool = false);
    Trip bookRide(const std::string& customerID, const std::string& cabTypeCategory, 
                  const std::string& pickup, const std::string& destination, double distanceKm,
                  bool isCarpool = false, bool autoComplete = true);
    Trip advanceRideState(const std::string& tripID, TripStatus nextStatus, int otpPin = 0);
    double cancelRide(const std::string& tripID);
    void triggerDriverSOS(const std::string& driverID, const std::string& reason);
    void updateDriverLocation(const std::string& driverID, const std::string& location, double lat = 18.5204, double lon = 73.8567);
    double rateDriverForTrip(const std::string& tripID, double rating);
    const Trip* findActiveTripForCustomer(const std::string& customerID) const;
    const Trip* findActiveTripForDriver(const std::string& driverID) const;
    const Trip* findTripByID(const std::string& tripID) const;

    // History & Telemetry
    std::vector<Trip> getCustomerTripHistory(const std::string& customerID) const;
    std::vector<Trip> getDriverTripHistory(const std::string& driverID) const;
    const std::vector<Trip>& getAllTrips() const;
    const AuditLedger& getAuditLedger() const;
    void logWalletRecharge(const std::string& customerID, double amount);

    // Template-powered Analytics & Diagnostics (Unit 6)
    double getAverageCustomerRating() const;
    double getAverageDriverRating() const;
    std::vector<std::string> getLiveTelemetryLogs() const;
    void runOOPDiagnostics() const;
};

#endif // BOOKINGMANAGER_H
