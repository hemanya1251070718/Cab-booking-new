#include "BookingManager.h"
#include "Exceptions.h"
#include "UIAnimations.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <iostream>

// Initialize static singleton instance pointer and global revenue counter
BookingManager* BookingManager::instance = nullptr;
double BookingManager::totalSystemRevenue = 0.0;

BookingManager::BookingManager()
    : activeSurgeStrategy(std::make_shared<PeakDemandSurgeStrategy>()),
      surgeModeName("peak") {
    loadData();
    if (customers.empty() && drivers.empty()) {
        initializeDefaultData();
    } else {
        ensureAdvancedFleet();
    }
    for (const auto& t : trips) {
        if (t.getStatus() == TripStatus::COMPLETED) {
            totalSystemRevenue += t.getFare();
        }
    }
}

BookingManager::~BookingManager() {
    saveData();
}

BookingManager* BookingManager::getInstance() {
    if (instance == nullptr) {
        instance = new BookingManager();
    }
    return instance;
}

double BookingManager::getTotalSystemRevenue() {
    return totalSystemRevenue;
}

void BookingManager::ensureAdvancedFleet() {
    bool hasEV = false;
    for (const auto& c : cabs) {
        if (c->getCabID() == "CAB401") { hasEV = true; break; }
    }
    if (!hasEV) {
        cabs.push_back(CabFactory::createCab(CabType::EV, "CAB401", "Tata Nexon EV Max", "MH-12-EV-401"));
    }

    bool hasVIP = false;
    for (const auto& d : drivers) {
        if (d->getId() == "DRV401") { hasVIP = true; break; }
    }
    if (!hasVIP) {
        drivers.push_back(std::make_shared<PremiumFleetDriver>(
            "DRV401", "Arjun Kapoor", "9899001122", "arjun.vip@cabs.in",
            "MH-12-VIP-401", "Koregaon Park", "CAB401", 4.98, "PLATINUM-EV-VIP", 1.15));
    }
    saveData();
}

void BookingManager::initializeDefaultData() {
    // Populate Cabs using CabFactory (Factory Pattern)
    cabs.push_back(CabFactory::createCab(CabType::MINI, "CAB101", "Maruti WagonR", "DL-01-MN-101"));
    cabs.push_back(CabFactory::createCab(CabType::MINI, "CAB102", "Hyundai Santro", "DL-01-MN-102"));
    cabs.push_back(CabFactory::createCab(CabType::SEDAN, "CAB201", "Honda Amaze", "DL-01-SD-201"));
    cabs.push_back(CabFactory::createCab(CabType::SEDAN, "CAB202", "Maruti Dzire", "DL-01-SD-202"));
    cabs.push_back(CabFactory::createCab(CabType::SUV, "CAB301", "Toyota Innova", "DL-01-SV-301"));
    cabs.push_back(CabFactory::createCab(CabType::SUV, "CAB302", "Mahindra XUV700", "DL-01-SV-302"));
    cabs.push_back(CabFactory::createCab(CabType::EV, "CAB401", "Tata Nexon EV Max", "MH-12-EV-401"));

    // Populate Drivers with Indian locations
    drivers.push_back(std::make_shared<Driver>("DRV101", "Rajesh Kumar", "9811223344", "rajesh@cabs.in", "DL-98211", "Connaught Place", "CAB101", 4.9));
    drivers.push_back(std::make_shared<Driver>("DRV102", "Amit Sharma", "9822334455", "amit@cabs.in", "DL-54321", "MG Road Metro", "CAB102", 4.8));
    drivers.push_back(std::make_shared<Driver>("DRV201", "Suresh Verma", "9833445566", "suresh@cabs.in", "DL-11223", "Marine Drive", "CAB201", 4.95));
    drivers.push_back(std::make_shared<Driver>("DRV202", "Vikram Singh", "9844556677", "vikram@cabs.in", "DL-44556", "Cyber City", "CAB202", 4.7));
    drivers.push_back(std::make_shared<Driver>("DRV301", "Ramesh Patel", "9855667788", "ramesh@cabs.in", "DL-77889", "Hitec City", "CAB301", 4.85));
    drivers.push_back(std::make_shared<Driver>("DRV302", "Sunil Yadav", "9866778899", "sunil@cabs.in", "DL-99001", "IGI Airport", "CAB302", 5.0));
    drivers.push_back(std::make_shared<PremiumFleetDriver>("DRV401", "Arjun Kapoor", "9899001122", "arjun.vip@cabs.in", "MH-12-VIP-401", "Koregaon Park", "CAB401", 4.98, "PLATINUM-EV-VIP", 1.15));

    // Populate Sample Demo Customers with Indian Names & Rupee Wallet Balances
    customers.push_back(std::make_shared<Customer>("CUST101", "Rahul Sharma", "9876543210", "rahul.sharma@gmail.com", 1500.00, 4.9));
    customers.push_back(std::make_shared<Customer>("CUST102", "Priya Patel", "9876543211", "priya.patel@gmail.com", 1250.50, 4.8));
    customers.push_back(std::make_shared<Customer>("CUST103", "Himanshu Satpute", "7249511721", "himanshu@gmail.com", 800.00, 5.0));
    customers.push_back(std::make_shared<Customer>("CUST104", "Ananya Deshmukh", "9834352901", "ananya.deshmukh@gmail.com", 3000.00, 5.0));

    saveData();
}

static std::string escapeCSV(const std::string& field) {
    if (field.find(',') == std::string::npos && field.find('"') == std::string::npos) {
        return field;
    }
    std::string out = "\"";
    for (char c : field) {
        if (c == '"') out += "\"\"";
        else out += c;
    }
    out += "\"";
    return out;
}

static std::vector<std::string> parseCSVRow(const std::string& line) {
    std::vector<std::string> cols;
    std::string cur;
    bool inQuotes = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '"') {
            if (inQuotes && i + 1 < line.size() && line[i + 1] == '"') {
                cur += '"';
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (c == ',' && !inQuotes) {
            cols.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    cols.push_back(cur);
    return cols;
}

void BookingManager::saveData() {
    // Save Customers (includes password in col 7 for persistent login across restarts)
    std::ofstream custFile("customers.csv");
    if (custFile.is_open() && custFile.good()) {
        for (const auto& c : customers) {
            custFile << escapeCSV(c->getId()) << "," << escapeCSV(c->getName()) << ","
                     << escapeCSV(c->getPhone()) << "," << escapeCSV(c->getEmail()) << ","
                     << c->getWalletBalance() << "," << c->getRating() << ","
                     << escapeCSV(c->getPassword()) << "\n";
        }
        custFile.close();
    }

    // Save Drivers (includes password in col 11 for persistent login across restarts)
    std::ofstream drvFile("drivers.csv");
    if (drvFile.is_open() && drvFile.good()) {
        for (const auto& d : drivers) {
            drvFile << escapeCSV(d->getId()) << "," << escapeCSV(d->getName()) << ","
                    << escapeCSV(d->getPhone()) << "," << escapeCSV(d->getEmail()) << ","
                    << escapeCSV(d->getLicenseNumber()) << "," << escapeCSV(d->getCurrentLocation()) << ","
                    << escapeCSV(d->getAssignedCabID()) << "," << (d->getAvailability() ? "1" : "0") << ","
                    << d->getTotalEarnings() << "," << d->getRating() << ","
                    << escapeCSV(d->getPassword()) << "\n";
        }
        drvFile.close();
    }

    // Save Cabs
    std::ofstream cabFile("cabs.csv");
    if (cabFile.is_open() && cabFile.good()) {
        for (const auto& cb : cabs) {
            cabFile << escapeCSV(cb->getCabType()) << "," << escapeCSV(cb->getCabID()) << ","
                    << escapeCSV(cb->getModel()) << "," << escapeCSV(cb->getPlateNumber()) << ","
                    << (cb->getIsBooked() ? "1" : "0") << "\n";
        }
        cabFile.close();
    }

    // Save Trips
    std::ofstream tripFile("trips.csv");
    if (tripFile.is_open() && tripFile.good()) {
        for (const auto& t : trips) {
            tripFile << escapeCSV(t.getTripID()) << "," << escapeCSV(t.getCustomerID()) << ","
                     << escapeCSV(t.getCustomerName()) << "," << escapeCSV(t.getDriverID()) << ","
                     << escapeCSV(t.getDriverName()) << "," << escapeCSV(t.getCabType()) << ","
                     << escapeCSV(t.getCabPlate()) << "," << escapeCSV(t.getPickupLocation()) << ","
                     << escapeCSV(t.getDropLocation()) << "," << t.getDistanceKm() << ","
                     << t.getFare() << "," << static_cast<int>(t.getStatus()) << ","
                     << escapeCSV(t.getTimestamp()) << "\n";
        }
        tripFile.close();
    }
}

void BookingManager::loadData() {
    // Load Customers
    std::ifstream custFile("customers.csv");
    if (custFile.is_open()) {
        customers.clear();
        std::string line;
        while (std::getline(custFile, line)) {
            if (line.empty()) continue;
            auto cols = parseCSVRow(line);
            if (cols.size() >= 6) {
                try {
                    auto cust = std::make_shared<Customer>(
                        cols[0], cols[1], cols[2], cols[3], std::stod(cols[4]), std::stod(cols[5]));
                    if (cols.size() >= 7 && !cols[6].empty()) {
                        cust->setPassword(cols[6]);
                    }
                    customers.push_back(cust);
                } catch (...) { continue; }
            }
        }
        custFile.close();
    }

    // Load Cabs
    std::ifstream cabFile("cabs.csv");
    if (cabFile.is_open()) {
        cabs.clear();
        std::string line;
        while (std::getline(cabFile, line)) {
            if (line.empty()) continue;
            auto cols = parseCSVRow(line);
            if (cols.size() >= 5) {
                try {
                    auto cab = CabFactory::createCabFromString(cols[0], cols[1], cols[2], cols[3]);
                    cab->setIsBooked(cols[4] == "1");
                    cabs.push_back(cab);
                } catch (...) { continue; }
            }
        }
        cabFile.close();
    }

    // Load Drivers
    std::ifstream drvFile("drivers.csv");
    if (drvFile.is_open()) {
        drivers.clear();
        std::string line;
        while (std::getline(drvFile, line)) {
            if (line.empty()) continue;
            auto cols = parseCSVRow(line);
            if (cols.size() >= 10) {
                try {
                    std::shared_ptr<Driver> driver;
                    if (cols[0] == "DRV401" || cols[4].find("VIP") != std::string::npos) {
                        driver = std::make_shared<PremiumFleetDriver>(
                            cols[0], cols[1], cols[2], cols[3], cols[4], cols[5], cols[6], std::stod(cols[9]));
                    } else {
                        driver = std::make_shared<Driver>(
                            cols[0], cols[1], cols[2], cols[3], cols[4], cols[5], cols[6], std::stod(cols[9]));
                    }
                    driver->setAvailability(cols[7] == "1");
                    double earned = std::stod(cols[8]);
                    if (earned > 0.0) {
                        // Restore raw earnings directly without re-applying VIP multiplier
                        driver->Driver::addEarnings(earned);
                    }
                    if (cols.size() >= 11 && !cols[10].empty()) {
                        driver->setPassword(cols[10]);
                    }
                    drivers.push_back(driver);
                } catch (...) { continue; }
            }
        }
        drvFile.close();
    }

    // Load Trips
    std::ifstream tripFile("trips.csv");
    if (tripFile.is_open()) {
        trips.clear();
        std::string line;
        while (std::getline(tripFile, line)) {
            if (line.empty()) continue;
            auto cols = parseCSVRow(line);
            if (cols.size() >= 13) {
                try {
                    Trip t(cols[0], cols[1], cols[2], cols[3], cols[4], cols[5], cols[6],
                           cols[7], cols[8], std::stod(cols[9]), std::stod(cols[10]),
                           static_cast<TripStatus>(std::stoi(cols[11])), cols[12]);
                    trips.push_back(t);
                } catch (...) { continue; }
            }
        }
        tripFile.close();
    }
}

std::shared_ptr<Customer> BookingManager::registerCustomer(const std::string& name, const std::string& phone, const std::string& email, double initialWallet) {
    std::string newID = "CUST" + std::to_string(101 + customers.size());
    auto newCust = std::make_shared<Customer>(newID, name, phone, email, initialWallet);
    customers.push_back(newCust);
    saveData();
    return newCust;
}

std::shared_ptr<Customer> BookingManager::loginCustomer(const std::string& customerID) {
    for (const auto& c : customers) {
        if (c->getId() == customerID) {
            return c;
        }
    }
    return nullptr;
}

std::shared_ptr<Customer> BookingManager::findCustomerByPhone(const std::string& phone) {
    for (const auto& c : customers) {
        if (c->getPhone() == phone) {
            return c;
        }
    }
    return nullptr;
}

const std::vector<std::shared_ptr<Customer>>& BookingManager::getAllCustomers() const {
    return customers;
}

std::shared_ptr<Driver> BookingManager::registerDriver(const std::string& name, const std::string& phone, const std::string& email,
                                                       const std::string& license, const std::string& model, const std::string& plate,
                                                       const std::string& category, const std::string& location) {
    std::string newDriverID = "DRV" + std::to_string(101 + drivers.size());
    std::string newCabID = "CAB" + std::to_string(101 + cabs.size());

    // Create Cab using Factory
    auto cab = CabFactory::createCabFromString(category, newCabID, model, plate);
    cabs.push_back(cab);

    // Create Driver
    auto driver = std::make_shared<Driver>(newDriverID, name, phone, email, license, location, newCabID, 5.0);
    drivers.push_back(driver);

    saveData();
    return driver;
}

void BookingManager::addDriver(std::shared_ptr<Driver> driver) {
    drivers.push_back(driver);
    saveData();
}

void BookingManager::addCab(std::shared_ptr<Cab> cab) {
    cabs.push_back(cab);
    saveData();
}

const std::vector<std::shared_ptr<Driver>>& BookingManager::getAllDrivers() const {
    return drivers;
}

const std::vector<std::shared_ptr<Cab>>& BookingManager::getAllCabs() const {
    return cabs;
}

std::shared_ptr<Cab> BookingManager::findCabByID(const std::string& cabID) {
    for (const auto& c : cabs) {
        if (c->getCabID() == cabID) return c;
    }
    return nullptr;
}

std::shared_ptr<Driver> BookingManager::findDriverByID(const std::string& driverID) {
    for (const auto& d : drivers) {
        if (d->getId() == driverID) return d;
    }
    return nullptr;
}

std::shared_ptr<Driver> BookingManager::findAvailableDriverForCabType(const std::string& cabTypeCategory) {
    std::string target = cabTypeCategory;
    std::transform(target.begin(), target.end(), target.begin(), ::tolower);

    for (const auto& d : drivers) {
        if (d->getAvailability() && !d->isSOSActive() && !d->getAssignedCabID().empty()) {
            auto cab = findCabByID(d->getAssignedCabID());
            if (cab && !cab->getIsBooked()) {
                std::string cType = cab->getCabType();
                std::transform(cType.begin(), cType.end(), cType.begin(), ::tolower);
                if (cType.find(target) != std::string::npos || target.find(cType) != std::string::npos) {
                    return d;
                }
            }
        }
    }
    return nullptr;
}

void BookingManager::setSurgeStrategy(const std::string& mode) {
    std::lock_guard<std::mutex> lock(managerMutex);
    std::string m = mode;
    std::transform(m.begin(), m.end(), m.begin(), ::tolower);
    surgeModeName = m;
    if (m == "standard") {
        activeSurgeStrategy = std::make_shared<StandardPricingStrategy>();
    } else if (m == "weather" || m == "monsoon") {
        activeSurgeStrategy = std::make_shared<WeatherSurgeStrategy>(1.35);
    } else if (m == "carpool") {
        activeSurgeStrategy = std::make_shared<EcoCarpoolStrategy>();
    } else {
        surgeModeName = "peak";
        activeSurgeStrategy = std::make_shared<PeakDemandSurgeStrategy>();
    }
}

double BookingManager::getCurrentSurgeMultiplier(bool isCarpool) const {
    if (isCarpool) {
        return 0.65; // 35% Smart Carpool Savings
    }
    int availableCount = 0;
    for (const auto& d : drivers) {
        if (d->getAvailability() && !d->isSOSActive()) {
            availableCount++;
        }
    }
    return activeSurgeStrategy ? activeSurgeStrategy->computeMultiplier(availableCount, static_cast<int>(drivers.size()), 0.0) : 1.0;
}

std::string BookingManager::getSurgeStrategyName() const {
    return activeSurgeStrategy ? activeSurgeStrategy->getStrategyName() : "Standard";
}

std::string BookingManager::getSurgeReason() const {
    return activeSurgeStrategy ? activeSurgeStrategy->getReason() : "Normal operation";
}

double BookingManager::estimateFare(const std::string& cabTypeCategory, double distanceKm, bool isCarpool) {
    std::lock_guard<std::mutex> lock(managerMutex);
    double multiplier = getCurrentSurgeMultiplier(isCarpool);

    std::string target = cabTypeCategory;
    std::transform(target.begin(), target.end(), target.begin(), ::tolower);

    for (const auto& c : cabs) {
        std::string cType = c->getCabType();
        std::transform(cType.begin(), cType.end(), cType.begin(), ::tolower);
        if (cType.find(target) != std::string::npos) {
            return c->calculateFare(distanceKm) * multiplier;
        }
    }
    
    auto tempCab = CabFactory::createCabFromString(cabTypeCategory, "TEMP", "Temp Model", "TEMP-00");
    return tempCab->calculateFare(distanceKm) * multiplier;
}

Trip BookingManager::bookRide(const std::string& customerID, const std::string& cabTypeCategory,
                              const std::string& pickup, const std::string& destination, double distanceKm,
                              bool isCarpool, bool autoComplete) {
    std::lock_guard<std::mutex> lock(managerMutex);
    auto customer = loginCustomer(customerID);
    if (!customer) {
        throw InvalidInputException("Customer ID", "Customer not found in the system.");
    }

    auto driver = findAvailableDriverForCabType(cabTypeCategory);
    if (!driver) {
        throw NoDriverAvailableException(cabTypeCategory);
    }

    auto cab = findCabByID(driver->getAssignedCabID());
    if (!cab) {
        throw NoDriverAvailableException(cabTypeCategory + " (Cab not linked)");
    }

    double multiplier = getCurrentSurgeMultiplier(isCarpool);
    double totalFare = cab->calculateFare(distanceKm) * multiplier;

    if (customer->getWalletBalance() < totalFare) {
        throw InsufficientBalanceException(totalFare, customer->getWalletBalance());
    }

    customer->deductWalletBalance(totalFare);

    std::string tripID = "TRIP" + std::to_string(1001 + trips.size());
    TripStatus initialStatus = autoComplete ? TripStatus::COMPLETED : TripStatus::DRIVER_ASSIGNED;

    Trip trip(tripID, customer->getId(), customer->getName(),
              driver->getId(), driver->getName(), cab->getCabType(),
              cab->getPlateNumber(), pickup, destination, distanceKm, totalFare,
              initialStatus, "", multiplier, isCarpool);

    if (autoComplete) {
        driver->addEarnings(totalFare * 0.85);
        totalSystemRevenue += totalFare;
        driver->setCurrentLocation(destination);
        driver->setAvailability(true);
        cab->setIsBooked(false);
    } else {
        driver->setAvailability(false);
        cab->setIsBooked(true);
    }

    customer->addTripToHistory(tripID);
    driver->addCompletedTrip(tripID);
    trips.push_back(trip);

    auditLedger.appendRecord("BOOKING", tripID, customer->getId(), totalFare, multiplier);
    liveTelemetryBuffer.push("BOOKED " + tripID + " (" + cab->getCabType() + ", Surge " + std::to_string(multiplier) + "x)");

    saveData();
    return trip;
}

Trip BookingManager::advanceRideState(const std::string& tripID, TripStatus nextStatus, int otpPin) {
    std::lock_guard<std::mutex> lock(managerMutex);
    for (auto& t : trips) {
        if (t.getTripID() == tripID) {
            if (nextStatus == TripStatus::IN_PROGRESS && otpPin != -1) {
                // Verify 4-digit OTP via friend function (Unit 2)
                if (!verifySecurityPass(t.getSecurityPass(), otpPin)) {
                    throw InvalidInputException("Security OTP", "Incorrect 4-digit boarding OTP PIN!");
                }
            }

            t.transitionTo(nextStatus);

            if (nextStatus == TripStatus::COMPLETED) {
                auto drv = findDriverByID(t.getDriverID());
                if (drv) {
                    drv->addEarnings(t.getFare() * 0.85);
                    drv->setCurrentLocation(t.getDropLocation());
                    drv->setAvailability(true);
                    auto cab = findCabByID(drv->getAssignedCabID());
                    if (cab) cab->setIsBooked(false);
                }
                totalSystemRevenue += t.getFare();
                auditLedger.appendRecord("COMPLETE", tripID, t.getDriverID(), t.getFare(), t.getSurgeMultiplier());
                liveTelemetryBuffer.push("COMPLETED " + tripID + " (Rs " + std::to_string(static_cast<int>(t.getFare())) + ")");
            } else {
                liveTelemetryBuffer.push("TRIP " + tripID + " -> " + t.getStatusString());
            }

            saveData();
            return t;
        }
    }
    throw InvalidInputException("Trip ID", "Trip not found: " + tripID);
}

void BookingManager::updateDriverLocation(const std::string& driverID, const std::string& location, double lat, double lon) {
    std::lock_guard<std::mutex> lock(managerMutex);
    auto drv = findDriverByID(driverID);
    if (!drv) {
        throw InvalidInputException("Driver ID", "Driver not found.");
    }
    drv->setCurrentLocation(location);
    drv->updateTelemetry(lat, lon, 14);
    liveTelemetryBuffer.push("GPS UPDATE " + driverID + " -> " + location);
    saveData();
}

double BookingManager::rateDriverForTrip(const std::string& tripID, double rating) {
    std::lock_guard<std::mutex> lock(managerMutex);
    for (const auto& t : trips) {
        if (t.getTripID() == tripID) {
            auto drv = findDriverByID(t.getDriverID());
            if (!drv) throw InvalidInputException("Driver ID", "Driver not found.");
            drv->updateRating(rating);
            liveTelemetryBuffer.push("RATED " + drv->getName() + " -> " + std::to_string(rating).substr(0, 3) + " stars");
            saveData();
            return drv->getRating();
        }
    }
    throw InvalidInputException("Trip ID", "Trip not found: " + tripID);
}

const Trip* BookingManager::findTripByID(const std::string& tripID) const {
    for (const auto& t : trips) {
        if (t.getTripID() == tripID) return &t;
    }
    return nullptr;
}

const Trip* BookingManager::findActiveTripForCustomer(const std::string& customerID) const {
    for (auto it = trips.rbegin(); it != trips.rend(); ++it) {
        if (it->getCustomerID() == customerID &&
            (it->getStatus() == TripStatus::DRIVER_ASSIGNED ||
             it->getStatus() == TripStatus::DRIVER_ARRIVING ||
             it->getStatus() == TripStatus::IN_PROGRESS ||
             it->getStatus() == TripStatus::REQUESTED)) {
            return &(*it);
        }
    }
    return nullptr;
}

const Trip* BookingManager::findActiveTripForDriver(const std::string& driverID) const {
    for (auto it = trips.rbegin(); it != trips.rend(); ++it) {
        if (it->getDriverID() == driverID &&
            (it->getStatus() == TripStatus::DRIVER_ASSIGNED ||
             it->getStatus() == TripStatus::DRIVER_ARRIVING ||
             it->getStatus() == TripStatus::IN_PROGRESS ||
             it->getStatus() == TripStatus::REQUESTED)) {
            return &(*it);
        }
    }
    return nullptr;
}

double BookingManager::cancelRide(const std::string& tripID) {
    std::lock_guard<std::mutex> lock(managerMutex);
    for (auto& t : trips) {
        if (t.getTripID() == tripID) {
            if (t.getStatus() == TripStatus::CANCELLED) {
                throw InvalidStateTransitionException("Cancelled", "Cancelled");
            }
            t.setStatus(TripStatus::CANCELLED);
            double refundAmount = t.getFare() * 0.90; // 90% refund (10% cancellation fee)
            auto cust = loginCustomer(t.getCustomerID());
            if (cust) {
                *cust + refundAmount; // Uses overloaded operator+ on Customer!
            }
            auto drv = findDriverByID(t.getDriverID());
            if (drv) {
                drv->setAvailability(true);
                auto cab = findCabByID(drv->getAssignedCabID());
                if (cab) cab->setIsBooked(false);
            }
            auditLedger.appendRecord("CANCEL", tripID, t.getCustomerID(), refundAmount, t.getSurgeMultiplier());
            liveTelemetryBuffer.push("CANCELLED " + tripID + " (Refunded Rs " + std::to_string(static_cast<int>(refundAmount)) + ")");
            saveData();
            return refundAmount;
        }
    }
    throw InvalidInputException("Trip ID", "Trip not found: " + tripID);
}

void BookingManager::triggerDriverSOS(const std::string& driverID, const std::string& reason) {
    std::lock_guard<std::mutex> lock(managerMutex);
    auto drv = findDriverByID(driverID);
    if (!drv) {
        throw InvalidInputException("Driver ID", "Driver not found for SOS alert.");
    }
    drv->triggerSOS(reason);
    auditLedger.appendRecord("SOS_ALERT", driverID, drv->getAssignedCabID(), 0.0, 1.0);
    liveTelemetryBuffer.push("SOS TRIGGERED by " + driverID + ": " + reason);
    saveData();
}

const AuditLedger& BookingManager::getAuditLedger() const {
    return auditLedger;
}

void BookingManager::logWalletRecharge(const std::string& customerID, double amount) {
    auditLedger.appendRecord("RECHARGE", customerID, customerID, amount, 1.0);
    liveTelemetryBuffer.push("WALLET RECHARGE " + customerID + ": +Rs " + std::to_string(static_cast<int>(amount)));
}

double BookingManager::getAverageCustomerRating() const {
    return calculateAverageRating(customers);
}

double BookingManager::getAverageDriverRating() const {
    return calculateAverageRating(drivers);
}

std::vector<std::string> BookingManager::getLiveTelemetryLogs() const {
    return liveTelemetryBuffer.getRecentItems();
}

void BookingManager::runOOPDiagnostics() const {
    std::cout << "\n============================================================\n";
    std::cout << "   CAB EXPRESS INDIA - OOP SYLLABUS (UNIT 2-6) DIAGNOSTICS  \n";
    std::cout << "============================================================\n";

    // Unit 2: Static Members, new/delete, Friend Function, this chaining
    std::cout << "[Unit 2] Static Counters -> Users Created: " << Person::getTotalUsersCreated()
              << " | Cabs Created: " << Cab::getTotalCabsCreated()
              << " | Security Passes: " << RideSecurityPass::getTotalPassesIssued() << "\n";
    std::cout << "[Unit 2] Global System Revenue (Static): Rs " << totalSystemRevenue << "\n";

    // Dynamic memory allocation (new) and explicit recovery (delete)
    RideSecurityPass* dynPass = new RideSecurityPass("DIAG-999", 4321);
    std::cout << "[Unit 2 & 3] Dynamic 'new' Object: " << *dynPass << "\n";

    // Unit 3: Copy Constructor (Deep Copy)
    RideSecurityPass copiedPass(*dynPass);
    std::cout << "[Unit 3] Deep Copied Object: " << copiedPass
              << " (Friend Verify PIN 4321: " << (verifySecurityPass(copiedPass, 4321) ? "PASS" : "FAIL") << ")\n";
    delete dynPass; // Explicit memory recovery (Unit 2)

    // Unit 4: Multiple & Multilevel Inheritance + Operator Overloading
    if (!drivers.empty()) {
        ITelemetryBeacon* beaconPtr = drivers.back().get(); // Multiple Inheritance interface pointer
        std::cout << "[Unit 4] Multiple Inheritance (ITelemetryBeacon): " << beaconPtr->getTelemetrySummary() << "\n";
    }
    if (!customers.empty()) {
        auditCustomerAccount(*customers.front()); // Friend Function
    }
    if (trips.size() >= 2) {
        double combinedFare = trips[0] + trips[1]; // Operator+ overloading
        std::cout << "[Unit 4] Operator+ on Two Trips: Rs " << combinedFare << "\n";
    }

    // Unit 5: File Handling (Binary Streams, seekg/tellg, Error Flags)
    std::cout << "[Unit 5] AuditLedger Stream Status: " << auditLedger.verifyStreamIntegrity() << "\n";

    // Unit 6: Generics (Templates) & Nested try-catch with Multiple Catch Clauses
    std::cout << "[Unit 6] Template Average Rating -> Customers: " << getAverageCustomerRating()
              << " | Drivers: " << getAverageDriverRating() << "\n";

    EntityRegistry<Customer> registry;
    for (const auto& c : customers) registry.add(c);
    std::cout << "[Unit 6] EntityRegistry<Customer> Count: " << registry.count() << "\n";

    // Nested Try-Catch + Multiple Catch Clauses + catch(...)
    try {
        try {
            if (customers.empty()) {
                throw InvalidInputException("Diagnostics", "No customers in registry");
            }
            if (registry.count() > 0) {
                std::cout << "[Unit 6] Subscript Operator[0]: " << *registry[0] << "\n";
            }
        } catch (const InvalidInputException& innerEx) {
            std::cout << "[Unit 6] Inner Catch Handled: " << innerEx.what() << "\n";
            throw; // Rethrow to outer handler
        }
    } catch (const InsufficientBalanceException& e) {
        std::cout << "[Unit 6] Outer Catch (Balance): " << e.what() << "\n";
    } catch (const CabBookingException& e) {
        std::cout << "[Unit 6] Outer Catch (CabBooking): " << e.what() << "\n";
    } catch (const std::exception& e) {
        std::cout << "[Unit 6] Outer Catch (std::exception): " << e.what() << "\n";
    } catch (...) {
        std::cout << "[Unit 6] Outer Catch-All (...): Unknown exception safely trapped.\n";
    }
    std::cout << "============================================================\n";
}

std::vector<Trip> BookingManager::getCustomerTripHistory(const std::string& customerID) const {
    std::vector<Trip> result;
    for (const auto& t : trips) {
        if (t.getCustomerID() == customerID) {
            result.push_back(t);
        }
    }
    return result;
}

std::vector<Trip> BookingManager::getDriverTripHistory(const std::string& driverID) const {
    std::vector<Trip> result;
    for (const auto& t : trips) {
        if (t.getDriverID() == driverID) {
            result.push_back(t);
        }
    }
    return result;
}

const std::vector<Trip>& BookingManager::getAllTrips() const {
    return trips;
}
