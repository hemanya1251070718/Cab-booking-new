#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <iomanip>
#include <cctype>

#include "BookingManager.h"
#include "Exceptions.h"
#include "TaxInvoice.h"
#include "FleetAnalytics.h"
#include "VoiceNavigationEngine.h"

// ============================================================================
// CAB EXPRESS INDIA - 100% PURE C++ HTTP WEB SERVER BACKEND
// No Python, no node, zero external runtimes.
// Uses native Windows Sockets (Winsock2) to serve static frontend (HTML/CSS/JS)
// and directly invokes C++ OOP classes (BookingManager, Customer, Driver, Cab,
// CabFactory, Trip) to handle all backend requests via HTTP REST API.
// ============================================================================

#define DEFAULT_PORT 8080
#define BUFFER_SIZE 65536

// URL Decoding utility for application/x-www-form-urlencoded
std::string urlDecode(const std::string& str) {
    std::string result;
    result.reserve(str.length());
    for (size_t i = 0; i < str.length(); ++i) {
        if (str[i] == '+') {
            result += ' ';
        } else if (str[i] == '%' && i + 2 < str.length()) {
            std::string hexStr = str.substr(i + 1, 2);
            char ch = static_cast<char>(std::strtol(hexStr.c_str(), nullptr, 16));
            result += ch;
            i += 2;
        } else {
            result += str[i];
        }
    }
    return result;
}

// JSON Escaping utility
std::string escapeJSON(const std::string& input) {
    std::ostringstream ss;
    for (char c : input) {
        if (c == '"') ss << "\\\"";
        else if (c == '\\') ss << "\\\\";
        else if (c == '\b') ss << "\\b";
        else if (c == '\f') ss << "\\f";
        else if (c == '\n') ss << "\\n";
        else if (c == '\r') ss << "\\r";
        else if (c == '\t') ss << "\\t";
        else ss << c;
    }
    return ss.str();
}

// Parse URL-encoded query or body into key-value map
std::map<std::string, std::string> parseFormData(const std::string& body) {
    std::map<std::string, std::string> params;
    std::stringstream ss(body);
    std::string item;
    while (std::getline(ss, item, '&')) {
        size_t eqPos = item.find('=');
        if (eqPos != std::string::npos) {
            std::string key = urlDecode(item.substr(0, eqPos));
            std::string val = urlDecode(item.substr(eqPos + 1));
            params[key] = val;
        } else if (!item.empty()) {
            params[urlDecode(item)] = "";
        }
    }
    return params;
}

// MIME type resolver
std::string getMimeType(const std::string& path) {
    if (path.rfind(".html") != std::string::npos || path.rfind(".htm") != std::string::npos) return "text/html; charset=utf-8";
    if (path.rfind(".css") != std::string::npos) return "text/css; charset=utf-8";
    if (path.rfind(".js") != std::string::npos) return "application/javascript; charset=utf-8";
    if (path.rfind(".json") != std::string::npos) return "application/json; charset=utf-8";
    if (path.rfind(".png") != std::string::npos) return "image/png";
    if (path.rfind(".jpg") != std::string::npos || path.rfind(".jpeg") != std::string::npos) return "image/jpeg";
    if (path.rfind(".svg") != std::string::npos) return "image/svg+xml";
    if (path.rfind(".ico") != std::string::npos) return "image/x-icon";
    if (path.rfind(".csv") != std::string::npos) return "text/csv; charset=utf-8";
    return "text/plain; charset=utf-8";
}

// Send complete HTTP response
void sendHttpResponse(SOCKET client, int statusCode, const std::string& statusText,
                      const std::string& contentType, const std::string& body) {
    std::ostringstream response;
    response << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n"
             << "Content-Type: " << contentType << "\r\n"
             << "Content-Length: " << body.length() << "\r\n"
             << "Cache-Control: no-store, no-cache, must-revalidate\r\n"
             << "Pragma: no-cache\r\n"
             << "Access-Control-Allow-Origin: *\r\n"
             << "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
             << "Access-Control-Allow-Headers: Content-Type\r\n"
             << "Connection: close\r\n\r\n"
             << body;
    std::string respStr = response.str();
    send(client, respStr.c_str(), static_cast<int>(respStr.length()), 0);
}

// Handle all POST actions using C++ OOP models
std::string handleApiPost(const std::map<std::string, std::string>& params) {
    BookingManager* manager = BookingManager::getInstance();
    auto itAction = params.find("action");
    std::string action = (itAction != params.end()) ? itAction->second : "";

    std::ostringstream json;

    try {
        // 1. PASSENGER LOGIN (Matches ID, Phone, or Email case-insensitively)
        if (action == "passenger_login") {
            auto itUser = params.find("username");
            auto itPass = params.find("password");
            std::string username = (itUser != params.end()) ? itUser->second : "";
            std::string password = (itPass != params.end()) ? itPass->second : "";

            std::string lowerUser = username;
            std::transform(lowerUser.begin(), lowerUser.end(), lowerUser.begin(), ::tolower);

            std::shared_ptr<Customer> cust = manager->loginCustomer(username);
            if (!cust) cust = manager->findCustomerByPhone(username);
            if (!cust) {
                for (const auto& c : manager->getAllCustomers()) {
                    std::string cid = c->getId(), cemail = c->getEmail();
                    std::transform(cid.begin(), cid.end(), cid.begin(), ::tolower);
                    std::transform(cemail.begin(), cemail.end(), cemail.begin(), ::tolower);
                    if (cid == lowerUser || cemail == lowerUser || c->getPhone() == username) {
                        cust = c;
                        break;
                    }
                }
            }

            if (!cust) {
                return "{\"status\":\"error\",\"message\":\"Customer not found with ID, Phone, or Email!\"}";
            }
            if (!cust->getPassword().empty() && !password.empty() && cust->getPassword() != password) {
                return "{\"status\":\"error\",\"message\":\"Incorrect passenger password!\"}";
            }

            json << "{\"status\":\"success\",\"role\":\"passenger\",\"user\":{"
                 << "\"id\":\"" << escapeJSON(cust->getId()) << "\","
                 << "\"name\":\"" << escapeJSON(cust->getName()) << "\","
                 << "\"phone\":\"" << escapeJSON(cust->getPhone()) << "\","
                 << "\"email\":\"" << escapeJSON(cust->getEmail()) << "\","
                 << "\"wallet\":" << std::fixed << std::setprecision(2) << cust->getWalletBalance() << ","
                 << "\"rating\":" << std::fixed << std::setprecision(1) << cust->getRating()
                 << "}}";
            return json.str();
        }

        // 2. PASSENGER SIGNUP
        if (action == "passenger_signup") {
            std::string name = params.count("name") ? params.at("name") : "";
            std::string phone = params.count("phone") ? params.at("phone") : "";
            std::string email = params.count("email") ? params.at("email") : "";
            double wallet = params.count("wallet") ? std::stod(params.at("wallet")) : 1500.0;
            std::string pass = params.count("password") ? params.at("password") : "pass123";

            if (manager->findCustomerByPhone(phone)) {
                return "{\"status\":\"error\",\"message\":\"Phone number already registered!\"}";
            }

            auto newCust = manager->registerCustomer(name, phone, email, wallet);
            if (newCust) {
                newCust->setPassword(pass);
                manager->saveData();
                json << "{\"status\":\"success\",\"role\":\"passenger\",\"user\":{"
                     << "\"id\":\"" << escapeJSON(newCust->getId()) << "\","
                     << "\"name\":\"" << escapeJSON(newCust->getName()) << "\","
                     << "\"phone\":\"" << escapeJSON(newCust->getPhone()) << "\","
                     << "\"email\":\"" << escapeJSON(newCust->getEmail()) << "\","
                     << "\"wallet\":" << std::fixed << std::setprecision(2) << newCust->getWalletBalance() << ","
                     << "\"rating\":" << std::fixed << std::setprecision(1) << newCust->getRating()
                     << "}}";
                return json.str();
            }
            return "{\"status\":\"error\",\"message\":\"Failed to create passenger account.\"}";
        }

        // 3. DRIVER LOGIN (Matches ID, Phone, License, or Email case-insensitively)
        if (action == "driver_login") {
            std::string username = params.count("username") ? params.at("username") : "";
            std::string password = params.count("password") ? params.at("password") : "";

            std::string lowerUser = username;
            std::transform(lowerUser.begin(), lowerUser.end(), lowerUser.begin(), ::tolower);

            std::shared_ptr<Driver> drv = manager->findDriverByID(username);
            if (!drv) {
                for (const auto& d : manager->getAllDrivers()) {
                    std::string did = d->getId(), dlic = d->getLicenseNumber(), demail = d->getEmail();
                    std::transform(did.begin(), did.end(), did.begin(), ::tolower);
                    std::transform(dlic.begin(), dlic.end(), dlic.begin(), ::tolower);
                    std::transform(demail.begin(), demail.end(), demail.begin(), ::tolower);
                    if (did == lowerUser || dlic == lowerUser || demail == lowerUser || d->getPhone() == username) {
                        drv = d;
                        break;
                    }
                }
            }

            if (!drv) {
                return "{\"status\":\"error\",\"message\":\"Driver profile not found!\"}";
            }
            bool isDefaultDemoPass = (drv->getPassword() == "pass123" && (password == "driver123" || password == "pass123"));
            if (!drv->getPassword().empty() && !password.empty() && drv->getPassword() != password && !isDefaultDemoPass) {
                return "{\"status\":\"error\",\"message\":\"Incorrect driver password!\"}";
            }

            auto cab = manager->findCabByID(drv->getAssignedCabID());
            std::string cabModel = cab ? cab->getModel() : "Unassigned";
            std::string cabPlate = cab ? cab->getPlateNumber() : "None";
            std::string cabType = cab ? cab->getCabType() : "Standard";

            json << "{\"status\":\"success\",\"role\":\"driver\",\"driver\":{"
                 << "\"id\":\"" << escapeJSON(drv->getId()) << "\","
                 << "\"name\":\"" << escapeJSON(drv->getName()) << "\","
                 << "\"phone\":\"" << escapeJSON(drv->getPhone()) << "\","
                 << "\"license\":\"" << escapeJSON(drv->getLicenseNumber()) << "\","
                 << "\"cabId\":\"" << escapeJSON(drv->getAssignedCabID()) << "\","
                 << "\"cabModel\":\"" << escapeJSON(cabModel) << "\","
                 << "\"cabPlate\":\"" << escapeJSON(cabPlate) << "\","
                 << "\"cabType\":\"" << escapeJSON(cabType) << "\","
                 << "\"location\":\"" << escapeJSON(drv->getCurrentLocation()) << "\","
                 << "\"isAvailable\":" << (drv->getAvailability() ? "true" : "false") << ","
                 << "\"earnings\":" << std::fixed << std::setprecision(2) << drv->getTotalEarnings() << ","
                 << "\"rating\":" << std::fixed << std::setprecision(1) << drv->getRating()
                 << "}}";
            return json.str();
        }

        // 4. DRIVER SIGNUP
        if (action == "driver_signup") {
            std::string name = params.count("name") ? params.at("name") : "";
            std::string phone = params.count("phone") ? params.at("phone") : "";
            std::string email = params.count("email") ? params.at("email") : "";
            std::string license = params.count("license") ? params.at("license") : "";
            std::string model = params.count("model") ? params.at("model") : "";
            std::string plate = params.count("plate") ? params.at("plate") : "";
            std::string category = params.count("category") ? params.at("category") : "sedan";
            std::string pass = params.count("password") ? params.at("password") : "driver123";

            auto newDrv = manager->registerDriver(name, phone, email, license, model, plate, category, "Pune City");
            if (newDrv) {
                newDrv->setPassword(pass);
                manager->saveData();

                json << "{\"status\":\"success\",\"role\":\"driver\",\"driver\":{"
                     << "\"id\":\"" << escapeJSON(newDrv->getId()) << "\","
                     << "\"name\":\"" << escapeJSON(newDrv->getName()) << "\","
                     << "\"phone\":\"" << escapeJSON(newDrv->getPhone()) << "\","
                     << "\"license\":\"" << escapeJSON(newDrv->getLicenseNumber()) << "\","
                     << "\"cabId\":\"" << escapeJSON(newDrv->getAssignedCabID()) << "\","
                     << "\"cabModel\":\"" << escapeJSON(model) << "\","
                     << "\"cabPlate\":\"" << escapeJSON(plate) << "\","
                     << "\"cabType\":\"" << escapeJSON(category) << "\","
                     << "\"location\":\"" << escapeJSON(newDrv->getCurrentLocation()) << "\","
                     << "\"isAvailable\":true,"
                     << "\"earnings\":0.00,"
                     << "\"rating\":5.0"
                     << "}}";
                return json.str();
            }
            return "{\"status\":\"error\",\"message\":\"Failed to register driver.\"}";
        }

        // 5. ESTIMATE FARES (Polymorphic calculateFare + Strategy Surge in C++)
        if (action == "estimate_fares") {
            double distance = params.count("distance") ? std::stod(params.at("distance")) : 5.0;
            bool isCarpool = params.count("is_carpool") && (params.at("is_carpool") == "true" || params.at("is_carpool") == "1");
            double miniFare = manager->estimateFare("mini", distance, isCarpool);
            double sedanFare = manager->estimateFare("sedan", distance, isCarpool);
            double suvFare = manager->estimateFare("suv", distance, isCarpool);
            double evFare = manager->estimateFare("ev", distance, isCarpool);
            double multiplier = manager->getCurrentSurgeMultiplier(isCarpool);

            json << "{\"status\":\"success\","
                 << "\"distance\":" << std::fixed << std::setprecision(1) << distance << ","
                 << "\"surgeMultiplier\":" << std::fixed << std::setprecision(2) << multiplier << ","
                 << "\"surgeStrategy\":\"" << escapeJSON(isCarpool ? "Smart Carpool / Eco Split" : manager->getSurgeStrategyName()) << "\","
                 << "\"surgeReason\":\"" << escapeJSON(isCarpool ? "35% shared-ride savings applied" : manager->getSurgeReason()) << "\","
                 << "\"fares\":{"
                 << "\"mini\":" << std::fixed << std::setprecision(2) << miniFare << ","
                 << "\"sedan\":" << std::fixed << std::setprecision(2) << sedanFare << ","
                 << "\"suv\":" << std::fixed << std::setprecision(2) << suvFare << ","
                 << "\"ev\":" << std::fixed << std::setprecision(2) << evFare
                 << "}}";
            return json.str();
        }

        // 6. BOOK RIDE (Dispatches driver in DRIVER_ASSIGNED state for Live Customer <-> Driver Portal Sync)
        if (action == "book_ride") {
            std::string custId = params.count("customer_id") ? params.at("customer_id") : "";
            std::string cabType = params.count("cab_type") ? params.at("cab_type") : "mini";
            std::string pickup = params.count("pickup") ? params.at("pickup") : "Pune";
            std::string dropoff = params.count("dropoff") ? params.at("dropoff") : "Airport";
            double distance = params.count("distance") ? std::stod(params.at("distance")) : 5.0;
            bool isCarpool = params.count("is_carpool") && (params.at("is_carpool") == "true" || params.at("is_carpool") == "1");
            bool autoComplete = params.count("auto_complete") && (params.at("auto_complete") == "true" || params.at("auto_complete") == "1");

            Trip trip = manager->bookRide(custId, cabType, pickup, dropoff, distance, isCarpool, autoComplete);
            auto cust = manager->loginCustomer(custId);
            auto drv = manager->findDriverByID(trip.getDriverID());
            auto cab = drv ? manager->findCabByID(drv->getAssignedCabID()) : nullptr;
            double updatedWallet = cust ? cust->getWalletBalance() : 0.0;

            json << "{\"status\":\"success\",\"trip\":{"
                 << "\"tripId\":\"" << escapeJSON(trip.getTripID()) << "\","
                 << "\"customerId\":\"" << escapeJSON(trip.getCustomerID()) << "\","
                 << "\"customerName\":\"" << escapeJSON(trip.getCustomerName()) << "\","
                 << "\"driverId\":\"" << escapeJSON(trip.getDriverID()) << "\","
                 << "\"driverName\":\"" << escapeJSON(trip.getDriverName()) << "\","
                 << "\"driverPhone\":\"" << escapeJSON(drv ? drv->getPhone() : "") << "\","
                 << "\"driverRating\":" << std::fixed << std::setprecision(1) << (drv ? drv->getRating() : 5.0) << ","
                 << "\"driverLocation\":\"" << escapeJSON(drv ? drv->getCurrentLocation() : "Pune") << "\","
                 << "\"cabModel\":\"" << escapeJSON(cab ? cab->getModel() : trip.getCabType()) << "\","
                 << "\"cabType\":\"" << escapeJSON(trip.getCabType()) << "\","
                 << "\"cabPlate\":\"" << escapeJSON(trip.getCabPlate()) << "\","
                 << "\"pickup\":\"" << escapeJSON(trip.getPickupLocation()) << "\","
                 << "\"dropoff\":\"" << escapeJSON(trip.getDropLocation()) << "\","
                 << "\"distance\":" << std::fixed << std::setprecision(1) << trip.getDistanceKm() << ","
                 << "\"fare\":" << std::fixed << std::setprecision(2) << trip.getFare() << ","
                 << "\"surgeMultiplier\":" << std::fixed << std::setprecision(2) << trip.getSurgeMultiplier() << ","
                 << "\"isCarpool\":" << (trip.getIsCarpool() ? "true" : "false") << ","
                 << "\"tripStatus\":" << static_cast<int>(trip.getStatus()) << ","
                 << "\"tripStatusText\":\"" << escapeJSON(trip.getStatusString()) << "\","
                 << "\"otpPin\":" << trip.getSecurityPass().getOtpPin() << ","
                 << "\"securityToken\":\"" << escapeJSON(trip.getSecurityPass().getSecurityToken()) << "\","
                 << "\"timestamp\":\"" << escapeJSON(trip.getTimestamp()) << "\","
                 << "\"updatedWallet\":" << std::fixed << std::setprecision(2) << updatedWallet
                 << "}}";
            return json.str();
        }

        // 6B. SYNC CUSTOMER LIVE RIDE STATE (Polled by Customer Portal)
        if (action == "sync_customer_ride") {
            std::string custId = params.count("customer_id") ? params.at("customer_id") : "";
            std::string tripId = params.count("trip_id") ? params.at("trip_id") : "";
            const Trip* tPtr = !tripId.empty() ? manager->findTripByID(tripId) : manager->findActiveTripForCustomer(custId);
            auto cust = manager->loginCustomer(custId);

            if (!tPtr) {
                json << "{\"status\":\"success\",\"hasTrip\":false,\"wallet\":"
                     << std::fixed << std::setprecision(2) << (cust ? cust->getWalletBalance() : 0.0) << "}";
                return json.str();
            }

            auto drv = manager->findDriverByID(tPtr->getDriverID());
            auto cab = drv ? manager->findCabByID(drv->getAssignedCabID()) : nullptr;

            json << "{\"status\":\"success\",\"hasTrip\":true,"
                 << "\"wallet\":" << std::fixed << std::setprecision(2) << (cust ? cust->getWalletBalance() : 0.0) << ","
                 << "\"trip\":{"
                 << "\"tripId\":\"" << escapeJSON(tPtr->getTripID()) << "\","
                 << "\"customerId\":\"" << escapeJSON(tPtr->getCustomerID()) << "\","
                 << "\"customerName\":\"" << escapeJSON(tPtr->getCustomerName()) << "\","
                 << "\"driverId\":\"" << escapeJSON(tPtr->getDriverID()) << "\","
                 << "\"driverName\":\"" << escapeJSON(tPtr->getDriverName()) << "\","
                 << "\"driverPhone\":\"" << escapeJSON(drv ? drv->getPhone() : "") << "\","
                 << "\"driverRating\":" << std::fixed << std::setprecision(1) << (drv ? drv->getRating() : 5.0) << ","
                 << "\"driverLocation\":\"" << escapeJSON(drv ? drv->getCurrentLocation() : "") << "\","
                 << "\"driverSosActive\":" << ((drv && drv->isSOSActive()) ? "true" : "false") << ","
                 << "\"cabModel\":\"" << escapeJSON(cab ? cab->getModel() : tPtr->getCabType()) << "\","
                 << "\"cabType\":\"" << escapeJSON(tPtr->getCabType()) << "\","
                 << "\"cabPlate\":\"" << escapeJSON(tPtr->getCabPlate()) << "\","
                 << "\"pickup\":\"" << escapeJSON(tPtr->getPickupLocation()) << "\","
                 << "\"dropoff\":\"" << escapeJSON(tPtr->getDropLocation()) << "\","
                 << "\"distance\":" << std::fixed << std::setprecision(1) << tPtr->getDistanceKm() << ","
                 << "\"fare\":" << std::fixed << std::setprecision(2) << tPtr->getFare() << ","
                 << "\"surgeMultiplier\":" << std::fixed << std::setprecision(2) << tPtr->getSurgeMultiplier() << ","
                 << "\"isCarpool\":" << (tPtr->getIsCarpool() ? "true" : "false") << ","
                 << "\"tripStatus\":" << static_cast<int>(tPtr->getStatus()) << ","
                 << "\"tripStatusText\":\"" << escapeJSON(tPtr->getStatusString()) << "\","
                 << "\"otpPin\":" << tPtr->getSecurityPass().getOtpPin() << ","
                 << "\"securityToken\":\"" << escapeJSON(tPtr->getSecurityPass().getSecurityToken()) << "\","
                 << "\"timestamp\":\"" << escapeJSON(tPtr->getTimestamp()) << "\""
                 << "}}";
            return json.str();
        }

        // 6C. SYNC DRIVER LIVE DISPATCH (Polled by Driver Portal)
        if (action == "sync_driver_dispatch") {
            std::string drvId = params.count("driver_id") ? params.at("driver_id") : "";
            auto drv = manager->findDriverByID(drvId);
            if (!drv) return "{\"status\":\"error\",\"message\":\"Driver not found.\"}";

            const Trip* active = manager->findActiveTripForDriver(drvId);
            json << "{\"status\":\"success\","
                 << "\"driver\":{"
                 << "\"id\":\"" << escapeJSON(drv->getId()) << "\","
                 << "\"location\":\"" << escapeJSON(drv->getCurrentLocation()) << "\","
                 << "\"isAvailable\":" << (drv->getAvailability() ? "true" : "false") << ","
                 << "\"earnings\":" << std::fixed << std::setprecision(2) << drv->getTotalEarnings() << ","
                 << "\"rating\":" << std::fixed << std::setprecision(2) << drv->getRating() << ","
                 << "\"sosActive\":" << (drv->isSOSActive() ? "true" : "false")
                 << "},";
            if (!active) {
                json << "\"hasActiveTrip\":false}";
            } else {
                auto cust = manager->loginCustomer(active->getCustomerID());
                json << "\"hasActiveTrip\":true,\"activeTrip\":{"
                     << "\"tripId\":\"" << escapeJSON(active->getTripID()) << "\","
                     << "\"customerId\":\"" << escapeJSON(active->getCustomerID()) << "\","
                     << "\"customerName\":\"" << escapeJSON(active->getCustomerName()) << "\","
                     << "\"customerPhone\":\"" << escapeJSON(cust ? cust->getPhone() : "") << "\","
                     << "\"pickup\":\"" << escapeJSON(active->getPickupLocation()) << "\","
                     << "\"dropoff\":\"" << escapeJSON(active->getDropLocation()) << "\","
                     << "\"distance\":" << std::fixed << std::setprecision(1) << active->getDistanceKm() << ","
                     << "\"fare\":" << std::fixed << std::setprecision(2) << active->getFare() << ","
                     << "\"isCarpool\":" << (active->getIsCarpool() ? "true" : "false") << ","
                     << "\"tripStatus\":" << static_cast<int>(active->getStatus()) << ","
                     << "\"tripStatusText\":\"" << escapeJSON(active->getStatusString()) << "\""
                     << "}}";
            }
            return json.str();
        }

        // 6D. ADVANCE RIDE STATE (Driver Arriving / Verify OTP -> Start / Complete Ride)
        if (action == "advance_ride_state") {
            std::string tripId = params.count("trip_id") ? params.at("trip_id") : "";
            int nextInt = params.count("next_status") ? std::stoi(params.at("next_status")) : 2;
            int otpPin = params.count("otp_pin") ? std::stoi(params.at("otp_pin")) : 0;

            Trip updated = manager->advanceRideState(tripId, static_cast<TripStatus>(nextInt), otpPin);
            auto drv = manager->findDriverByID(updated.getDriverID());

            json << "{\"status\":\"success\","
                 << "\"tripId\":\"" << escapeJSON(updated.getTripID()) << "\","
                 << "\"tripStatus\":" << static_cast<int>(updated.getStatus()) << ","
                 << "\"tripStatusText\":\"" << escapeJSON(updated.getStatusString()) << "\","
                 << "\"driverEarnings\":" << std::fixed << std::setprecision(2) << (drv ? drv->getTotalEarnings() : 0.0) << ","
                 << "\"driverAvailable\":" << ((drv && drv->getAvailability()) ? "true" : "false")
                 << "}";
            return json.str();
        }

        // 6E. UPDATE DRIVER LOCATION (Persisted in C++ Driver & ITelemetryBeacon)
        if (action == "update_driver_location") {
            std::string drvId = params.count("driver_id") ? params.at("driver_id") : "";
            std::string location = params.count("location") ? params.at("location") : "Pune City";
            double lat = params.count("lat") ? std::stod(params.at("lat")) : 18.5204;
            double lon = params.count("lon") ? std::stod(params.at("lon")) : 73.8567;
            manager->updateDriverLocation(drvId, location, lat, lon);
            json << "{\"status\":\"success\",\"driverId\":\"" << escapeJSON(drvId) << "\",\"location\":\"" << escapeJSON(location) << "\"}";
            return json.str();
        }

        // 6F. RATE DRIVER FOR TRIP
        if (action == "rate_driver") {
            std::string tripId = params.count("trip_id") ? params.at("trip_id") : "";
            double rating = params.count("rating") ? std::stod(params.at("rating")) : 5.0;
            double newAvg = manager->rateDriverForTrip(tripId, rating);
            json << "{\"status\":\"success\",\"newDriverRating\":" << std::fixed << std::setprecision(2) << newAvg << "}";
            return json.str();
        }

        // 7. ADD FUNDS (Method Overloading in C++ + Binary Ledger)
        if (action == "add_funds") {
            std::string custId = params.count("customer_id") ? params.at("customer_id") : "";
            double amount = params.count("amount") ? std::stod(params.at("amount")) : 500.0;
            std::string method = params.count("method") ? params.at("method") : "UPI / PhonePe";

            auto cust = manager->loginCustomer(custId);
            if (!cust) return "{\"status\":\"error\",\"message\":\"Customer not found.\"}";

            cust->addWalletBalance(amount, method);
            manager->logWalletRecharge(custId, amount);
            manager->saveData();

            json << "{\"status\":\"success\","
                 << "\"customerId\":\"" << escapeJSON(cust->getId()) << "\","
                 << "\"added\":" << std::fixed << std::setprecision(2) << amount << ","
                 << "\"method\":\"" << escapeJSON(method) << "\","
                 << "\"wallet\":" << std::fixed << std::setprecision(2) << cust->getWalletBalance()
                 << "}";
            return json.str();
        }

        // 7B. SET SURGE PRICING STRATEGY (Strategy Pattern)
        if (action == "set_surge_mode") {
            std::string mode = params.count("mode") ? params.at("mode") : "peak";
            manager->setSurgeStrategy(mode);
            json << "{\"status\":\"success\","
                 << "\"strategy\":\"" << escapeJSON(manager->getSurgeStrategyName()) << "\","
                 << "\"reason\":\"" << escapeJSON(manager->getSurgeReason()) << "\","
                 << "\"multiplier\":" << std::fixed << std::setprecision(2) << manager->getCurrentSurgeMultiplier(false)
                 << "}";
            return json.str();
        }

        // 7C. CANCEL RIDE & REFUND (State Machine + operator+)
        if (action == "cancel_ride") {
            std::string tripId = params.count("trip_id") ? params.at("trip_id") : "";
            double refund = manager->cancelRide(tripId);
            json << "{\"status\":\"success\","
                 << "\"tripId\":\"" << escapeJSON(tripId) << "\","
                 << "\"refundAmount\":" << std::fixed << std::setprecision(2) << refund
                 << "}";
            return json.str();
        }

        // 7D. TRIGGER DRIVER SOS ALERT (Multiple Inheritance ITelemetryBeacon)
        if (action == "trigger_sos") {
            std::string drvId = params.count("driver_id") ? params.at("driver_id") : "";
            std::string reason = params.count("reason") ? params.at("reason") : "Emergency Dispatch Panic Triggered";
            manager->triggerDriverSOS(drvId, reason);
            json << "{\"status\":\"success\",\"message\":\"SOS Emergency Protocol activated & logged to Binary Ledger!\"}";
            return json.str();
        }

        // 7E. GET OOP TELEMETRY & BINARY AUDIT LEDGER (Units 2-6 Live Stats)
        if (action == "get_oop_telemetry") {
            const auto& ledger = manager->getAuditLedger();
            auto recentRecs = ledger.readRecentRecords(10);
            auto logs = manager->getLiveTelemetryLogs();

            json << "{\"status\":\"success\","
                 << "\"staticCounters\":{"
                 << "\"totalUsers\":" << Person::getTotalUsersCreated() << ","
                 << "\"totalCabs\":" << Cab::getTotalCabsCreated() << ","
                 << "\"totalPasses\":" << RideSecurityPass::getTotalPassesIssued() << ","
                 << "\"totalRevenue\":" << std::fixed << std::setprecision(2) << BookingManager::getTotalSystemRevenue()
                 << "},"
                 << "\"templates\":{"
                 << "\"avgCustomerRating\":" << std::fixed << std::setprecision(2) << manager->getAverageCustomerRating() << ","
                 << "\"avgDriverRating\":" << std::fixed << std::setprecision(2) << manager->getAverageDriverRating()
                 << "},"
                 << "\"binaryLedger\":{"
                 << "\"fileSizeBytes\":" << ledger.getBinaryFileSizeBytes() << ","
                 << "\"totalRecords\":" << ledger.getTotalBinaryRecords() << ","
                 << "\"streamStatus\":\"" << escapeJSON(ledger.verifyStreamIntegrity()) << "\","
                 << "\"records\":[";
            for (size_t i = 0; i < recentRecs.size(); ++i) {
                if (i > 0) json << ",";
                json << "{"
                     << "\"event\":\"" << escapeJSON(recentRecs[i].eventType) << "\","
                     << "\"ref\":\"" << escapeJSON(recentRecs[i].referenceID) << "\","
                     << "\"actor\":\"" << escapeJSON(recentRecs[i].actorID) << "\","
                     << "\"amount\":" << std::fixed << std::setprecision(2) << recentRecs[i].amount << ","
                     << "\"surge\":" << std::fixed << std::setprecision(2) << recentRecs[i].surgeMultiplier << ","
                     << "\"time\":\"" << escapeJSON(recentRecs[i].timestamp) << "\""
                     << "}";
            }
            json << "]},"
                 << "\"surgeStrategy\":\"" << escapeJSON(manager->getSurgeStrategyName()) << "\","
                 << "\"surgeMultiplier\":" << std::fixed << std::setprecision(2) << manager->getCurrentSurgeMultiplier(false)
                 << "}";
            return json.str();
        }

        // 7F. GENERATE TAX INVOICE & RECEIPT (Unit 4 IPrintable + Unit 5 ostream/iomanip)
        if (action == "generate_receipt") {
            std::string tripId = params.count("trip_id") ? params.at("trip_id") : "";
            bool isCorporate = (params.count("corporate") && params.at("corporate") == "1");
            const Trip* tripPtr = manager->findTripByID(tripId);
            if (!tripPtr) {
                return "{\"status\":\"error\",\"message\":\"Trip not found for receipt generation.\"}";
            }

            std::unique_ptr<StandardTaxInvoice> inv;
            if (isCorporate) {
                inv.reset(new CorporateGSTInvoice(*tripPtr));
            } else {
                inv.reset(new StandardTaxInvoice(*tripPtr));
            }
            inv->exportToTextFile(".");

            json << "{\"status\":\"success\","
                 << "\"invoiceNumber\":\"" << escapeJSON(inv->getInvoiceNumber()) << "\","
                 << "\"tripId\":\"" << escapeJSON(tripPtr->getTripID()) << "\","
                 << "\"baseCharge\":" << std::fixed << std::setprecision(2) << inv->getBaseCharge() << ","
                 << "\"platformFee\":" << std::fixed << std::setprecision(2) << inv->getPlatformFee() << ","
                 << "\"cgst\":" << std::fixed << std::setprecision(2) << inv->getCgstAmount() << ","
                 << "\"sgst\":" << std::fixed << std::setprecision(2) << inv->getSgstAmount() << ","
                 << "\"netTotal\":" << std::fixed << std::setprecision(2) << inv->getNetPayable() << ","
                 << "\"totalInvoicesGenerated\":" << StandardTaxInvoice::getTotalInvoicesGenerated() << ","
                 << "\"formattedText\":\"" << escapeJSON(inv->generateFormattedReceipt()) << "\""
                 << "}";
            return json.str();
        }

        // 7G. EXTRA ANALYTICS ENGINE (Unit 6 MetricAggregator<T> Template & STL Algorithms)
        if (action == "get_fleet_analytics") {
            FleetAnalyticsSnapshot snap = FleetAnalyticsEngine::computeSnapshot(
                manager->getAllTrips(), manager->getAllDrivers(), manager->getAllCabs());

            json << "{\"status\":\"success\","
                 << "\"totalTrips\":" << snap.totalTrips << ","
                 << "\"completedTrips\":" << snap.completedTrips << ","
                 << "\"cancelledTrips\":" << snap.cancelledTrips << ","
                 << "\"activeTrips\":" << snap.activeTrips << ","
                 << "\"completionRatePct\":" << std::fixed << std::setprecision(1) << snap.completionRatePct << ","
                 << "\"totalRevenue\":" << std::fixed << std::setprecision(2) << snap.totalRevenue << ","
                 << "\"averageFare\":" << std::fixed << std::setprecision(2) << snap.averageFare << ","
                 << "\"maxFare\":" << std::fixed << std::setprecision(2) << snap.maxFare << ","
                 << "\"fareStdDev\":" << std::fixed << std::setprecision(2) << snap.fareStdDev << ","
                 << "\"totalDistanceKm\":" << std::fixed << std::setprecision(2) << snap.totalDistanceKm << ","
                 << "\"averageDistanceKm\":" << std::fixed << std::setprecision(2) << snap.averageDistanceKm << ","
                 << "\"totalCabs\":" << snap.totalCabs << ","
                 << "\"busyCabs\":" << snap.busyCabs << ","
                 << "\"fleetUtilizationPct\":" << std::fixed << std::setprecision(1) << snap.fleetUtilizationPct << ","
                 << "\"topDriverName\":\"" << escapeJSON(snap.topDriverName) << "\","
                 << "\"topDriverEarnings\":" << std::fixed << std::setprecision(2) << snap.topDriverEarnings << ","
                 << "\"categories\":[";
            bool firstCat = true;
            for (const auto& kv : snap.categoryBreakdown) {
                if (!firstCat) json << ",";
                firstCat = false;
                json << "{"
                     << "\"category\":\"" << escapeJSON(kv.first) << "\","
                     << "\"trips\":" << kv.second.tripCount << ","
                     << "\"revenue\":" << std::fixed << std::setprecision(2) << kv.second.totalRevenue << ","
                     << "\"distance\":" << std::fixed << std::setprecision(2) << kv.second.totalDistance
                     << "}";
            }
            json << "]}";
            return json.str();
        }

        // 7H. VOICE NAVIGATION MANEUVER SYNTHESIZER (Unit 4 Polymorphism + Unit 6 Exception Handling)
        if (action == "get_voice_maneuvers") {
            std::string pickup = params.count("pickup") ? params.at("pickup") : "";
            std::string drop = params.count("drop") ? params.at("drop") : "";
            std::string routeTag = params.count("route_tag") ? params.at("route_tag") : "FASTEST";
            double distKm = 0.0;
            if (params.count("distance_km") && !params.at("distance_km").empty()) {
                try { distKm = std::stod(params.at("distance_km")); } catch (...) { distKm = 5.0; }
            }
            if ((pickup.empty() || drop.empty()) && params.count("trip_id")) {
                const Trip* t = manager->findTripByID(params.at("trip_id"));
                if (t) {
                    pickup = t->getPickupLocation();
                    drop = t->getDropLocation();
                    distKm = t->getDistanceKm();
                }
            }

            try {
                auto seq = VoiceNavigationEngine::buildManeuverSequence(pickup, drop, distKm, routeTag);
                json << "{\"status\":\"success\",\"maneuvers\":[";
                for (size_t i = 0; i < seq.size(); ++i) {
                    if (i > 0) json << ",";
                    json << "{"
                         << "\"type\":\"" << escapeJSON(seq[i]->getManeuverType()) << "\","
                         << "\"icon\":\"" << escapeJSON(seq[i]->getIcon()) << "\","
                         << "\"road\":\"" << escapeJSON(seq[i]->getRoadName()) << "\","
                         << "\"distanceMeters\":" << std::fixed << std::setprecision(0) << seq[i]->getDistanceMeters() << ","
                         << "\"spokenPrompt\":\"" << escapeJSON(seq[i]->getSpokenPrompt()) << "\""
                         << "}";
                }
                json << "]}";
                return json.str();
            } catch (const NavigationRouteException& ex) {
                json << "{\"status\":\"error\",\"message\":\"" << escapeJSON(ex.what()) << "\"}";
                return json.str();
            }
        }

        // 8. TOGGLE DRIVER STATUS
        if (action == "toggle_driver_status") {
            std::string drvId = params.count("driver_id") ? params.at("driver_id") : "";
            auto drv = manager->findDriverByID(drvId);
            if (!drv) return "{\"status\":\"error\",\"message\":\"Driver not found.\"}";

            bool newAvail = !drv->getAvailability();
            drv->setAvailability(newAvail);
            manager->saveData();

            json << "{\"status\":\"success\","
                 << "\"driverId\":\"" << escapeJSON(drv->getId()) << "\","
                 << "\"isAvailable\":" << (newAvail ? "true" : "false") << ","
                 << "\"statusText\":\"" << (newAvail ? "Available" : "On Trip / Offline") << "\""
                 << "}";
            return json.str();
        }

        // 9. GET ALL DATA (Admin Telemetry & Roster)
        if (action == "get_all_data") {
            json << "{\"status\":\"success\",\"customers\":[";
            const auto& customers = manager->getAllCustomers();
            for (size_t i = 0; i < customers.size(); ++i) {
                const auto& c = customers[i];
                if (i > 0) json << ",";
                json << "{"
                     << "\"id\":\"" << escapeJSON(c->getId()) << "\","
                     << "\"name\":\"" << escapeJSON(c->getName()) << "\","
                     << "\"phone\":\"" << escapeJSON(c->getPhone()) << "\","
                     << "\"email\":\"" << escapeJSON(c->getEmail()) << "\","
                     << "\"wallet\":" << std::fixed << std::setprecision(2) << c->getWalletBalance() << ","
                     << "\"rating\":" << std::fixed << std::setprecision(1) << c->getRating()
                     << "}";
            }
            json << "],\"drivers\":[";
            const auto& drivers = manager->getAllDrivers();
            for (size_t i = 0; i < drivers.size(); ++i) {
                const auto& d = drivers[i];
                if (i > 0) json << ",";
                json << "{"
                     << "\"id\":\"" << escapeJSON(d->getId()) << "\","
                     << "\"name\":\"" << escapeJSON(d->getName()) << "\","
                     << "\"phone\":\"" << escapeJSON(d->getPhone()) << "\","
                     << "\"license\":\"" << escapeJSON(d->getLicenseNumber()) << "\","
                     << "\"cabId\":\"" << escapeJSON(d->getAssignedCabID()) << "\","
                     << "\"location\":\"" << escapeJSON(d->getCurrentLocation()) << "\","
                     << "\"isAvailable\":" << (d->getAvailability() ? "true" : "false") << ","
                     << "\"earnings\":" << std::fixed << std::setprecision(2) << d->getTotalEarnings() << ","
                     << "\"rating\":" << std::fixed << std::setprecision(1) << d->getRating()
                     << "}";
            }
            json << "],\"trips\":[";
            const auto& trips = manager->getAllTrips();
            for (size_t i = 0; i < trips.size(); ++i) {
                const auto& t = trips[i];
                if (i > 0) json << ",";
                json << "{"
                     << "\"tripId\":\"" << escapeJSON(t.getTripID()) << "\","
                     << "\"customerId\":\"" << escapeJSON(t.getCustomerID()) << "\","
                     << "\"customerName\":\"" << escapeJSON(t.getCustomerName()) << "\","
                     << "\"driverId\":\"" << escapeJSON(t.getDriverID()) << "\","
                     << "\"driverName\":\"" << escapeJSON(t.getDriverName()) << "\","
                     << "\"cabType\":\"" << escapeJSON(t.getCabType()) << "\","
                     << "\"cabPlate\":\"" << escapeJSON(t.getCabPlate()) << "\","
                     << "\"pickup\":\"" << escapeJSON(t.getPickupLocation()) << "\","
                     << "\"drop\":\"" << escapeJSON(t.getDropLocation()) << "\","
                     << "\"distance\":" << std::fixed << std::setprecision(1) << t.getDistanceKm() << ","
                     << "\"fare\":" << std::fixed << std::setprecision(2) << t.getFare() << ","
                     << "\"status\":" << static_cast<int>(t.getStatus()) << ","
                     << "\"timestamp\":\"" << escapeJSON(t.getTimestamp()) << "\""
                     << "}";
            }
            json << "]}";
            return json.str();
        }

        return "{\"status\":\"error\",\"message\":\"Unknown action requested.\"}";

    } catch (const InsufficientBalanceException& e) {
        std::ostringstream err;
        err << "{\"status\":\"error\",\"type\":\"InsufficientBalance\",\"message\":\"" << escapeJSON(e.what()) << "\"}";
        return err.str();
    } catch (const NoDriverAvailableException& e) {
        std::ostringstream err;
        err << "{\"status\":\"error\",\"type\":\"NoDriver\",\"message\":\"" << escapeJSON(e.what()) << "\"}";
        return err.str();
    } catch (const InvalidStateTransitionException& e) {
        std::ostringstream err;
        err << "{\"status\":\"error\",\"type\":\"InvalidState\",\"message\":\"" << escapeJSON(e.what()) << "\"}";
        return err.str();
    } catch (const FileIOException& e) {
        std::ostringstream err;
        err << "{\"status\":\"error\",\"type\":\"FileIO\",\"message\":\"" << escapeJSON(e.what()) << "\"}";
        return err.str();
    } catch (const CabBookingException& e) {
        std::ostringstream err;
        err << "{\"status\":\"error\",\"type\":\"CabBooking\",\"message\":\"" << escapeJSON(e.what()) << "\"}";
        return err.str();
    } catch (const std::exception& e) {
        std::ostringstream err;
        err << "{\"status\":\"error\",\"type\":\"System\",\"message\":\"" << escapeJSON(e.what()) << "\"}";
        return err.str();
    } catch (...) {
        return "{\"status\":\"error\",\"type\":\"Unknown\",\"message\":\"An unexpected error occurred.\"}";
    }
}

// Thread procedure to handle an accepted HTTP client connection
DWORD WINAPI ClientHandler(LPVOID lpParam) {
    SOCKET client = (SOCKET)lpParam;
    DWORD timeoutMs = 5000;
    setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeoutMs, sizeof(timeoutMs));

    std::string requestStr;
    char buffer[BUFFER_SIZE];
    size_t headerEnd = std::string::npos;

    // 1. Read until full HTTP headers (\r\n\r\n) arrive
    while ((headerEnd = requestStr.find("\r\n\r\n")) == std::string::npos) {
        int bytesReceived = recv(client, buffer, BUFFER_SIZE - 1, 0);
        if (bytesReceived <= 0) break;
        requestStr.append(buffer, bytesReceived);
        if (requestStr.size() > 1048576) break; // 1MB safety cap
    }

    if (requestStr.empty()) {
        closesocket(client);
        return 0;
    }

    // 2. Parse Content-Length & handle Expect: 100-continue
    std::string headersPart = (headerEnd != std::string::npos) ? requestStr.substr(0, headerEnd) : requestStr;
    std::string lowerHeaders = headersPart;
    std::transform(lowerHeaders.begin(), lowerHeaders.end(), lowerHeaders.begin(), ::tolower);

    if (lowerHeaders.find("expect: 100-continue") != std::string::npos) {
        const char* contResp = "HTTP/1.1 100 Continue\r\n\r\n";
        send(client, contResp, 25, 0);
    }

    size_t contentLength = 0;
    size_t clPos = lowerHeaders.find("content-length:");
    if (clPos != std::string::npos) {
        size_t valStart = clPos + 15;
        size_t lineEnd = lowerHeaders.find("\r\n", valStart);
        std::string clStr = lowerHeaders.substr(valStart, lineEnd - valStart);
        contentLength = static_cast<size_t>(std::strtoul(clStr.c_str(), nullptr, 10));
    }

    // 3. Ensure full POST body up to Content-Length is received across TCP packets
    if (headerEnd != std::string::npos && contentLength > 0) {
        size_t bodyStart = headerEnd + 4;
        while (requestStr.size() - bodyStart < contentLength) {
            int bytesReceived = recv(client, buffer, BUFFER_SIZE - 1, 0);
            if (bytesReceived <= 0) break;
            requestStr.append(buffer, bytesReceived);
        }
    }

    std::istringstream reqStream(requestStr);
    std::string method, url, proto;
    reqStream >> method >> url >> proto;

    // Handle OPTIONS Pre-flight CORS request
    if (method == "OPTIONS") {
        sendHttpResponse(client, 200, "OK", "text/plain", "");
        closesocket(client);
        return 0;
    }

    // Handle POST API requests
    if (method == "POST") {
        std::string body = "";
        if (headerEnd != std::string::npos) {
            body = requestStr.substr(headerEnd + 4, contentLength > 0 ? contentLength : std::string::npos);
        }

        std::map<std::string, std::string> params = parseFormData(body);
        std::string jsonResponse = handleApiPost(params);
        sendHttpResponse(client, 200, "OK", "application/json; charset=utf-8", jsonResponse);
        closesocket(client);
        return 0;
    }

    // Handle GET static files (HTML, CSS, JS, etc.)
    if (method == "GET") {
        std::string filePath = url;
        // Strip query string if present
        size_t qPos = filePath.find('?');
        if (qPos != std::string::npos) {
            filePath = filePath.substr(0, qPos);
        }

        if (filePath == "/" || filePath.empty()) {
            filePath = "/index.html";
        }

        // Relative local path
        if (filePath.front() == '/') {
            filePath = filePath.substr(1);
        }

        std::ifstream file(filePath, std::ios::binary);
        if (file.is_open()) {
            std::ostringstream content;
            content << file.rdbuf();
            std::string fileData = content.str();
            std::string mime = getMimeType(filePath);
            sendHttpResponse(client, 200, "OK", mime, fileData);
        } else {
            std::string notFound = "<html><body><h1>404 Not Found</h1><p>File not found: " + filePath + "</p></body></html>";
            sendHttpResponse(client, 404, "Not Found", "text/html; charset=utf-8", notFound);
        }
    }

    closesocket(client);
    return 0;
}

int main(int argc, char* argv[]) {
    int port = DEFAULT_PORT;
    if (argc >= 2) {
        port = std::atoi(argv[1]);
        if (port <= 0) port = DEFAULT_PORT;
    }

    // Initialize Winsock
    WSADATA wsaData;
    int wsaRes = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (wsaRes != 0) {
        std::cerr << "[ERROR] WSAStartup failed with code: " << wsaRes << std::endl;
        return 1;
    }

    // Initialize C++ Singleton BookingManager
    BookingManager* manager = BookingManager::getInstance();

    // Create IPv4 TCP listening socket
    SOCKET listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSocket == INVALID_SOCKET) {
        std::cerr << "[ERROR] Socket creation failed: " << WSAGetLastError() << std::endl;
        WSACleanup();
        return 1;
    }

    // Allow socket address reuse
    BOOL opt = TRUE;
    setsockopt(listenSocket, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(static_cast<u_short>(port));
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(listenSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        std::cerr << "[ERROR] Bind failed on port " << port << ": " << WSAGetLastError() << std::endl;
        closesocket(listenSocket);
        WSACleanup();
        return 1;
    }

    if (listen(listenSocket, SOMAXCONN) == SOCKET_ERROR) {
        std::cerr << "[ERROR] Listen failed: " << WSAGetLastError() << std::endl;
        closesocket(listenSocket);
        WSACleanup();
        return 1;
    }

    std::cout << "============================================================" << std::endl;
    std::cout << " CAB EXPRESS INDIA - 100% PURE C++ WEB SERVER BACKEND" << std::endl;
    std::cout << " • Winsock2 HTTP Server running natively in C++" << std::endl;
    std::cout << " • 100% Logic in OOP models: Customer, Driver, Cab, BookingManager" << std::endl;
    std::cout << " • Data Persistence: customers.csv, drivers.csv, trips.csv" << std::endl;
    std::cout << " • Active Customers: " << manager->getAllCustomers().size() << " | Active Drivers: " << manager->getAllDrivers().size() << std::endl;
    std::cout << " • Serving Web App on: http://localhost:" << port << "/" << std::endl;
    std::cout << "============================================================" << std::endl;
    std::cout << "Server is ready! Open http://localhost:" << port << "/ in your browser." << std::endl;

    while (true) {
        sockaddr_in clientAddr;
        int clientAddrLen = sizeof(clientAddr);
        SOCKET clientSocket = accept(listenSocket, (sockaddr*)&clientAddr, &clientAddrLen);

        if (clientSocket != INVALID_SOCKET) {
            HANDLE hThread = CreateThread(NULL, 0, ClientHandler, (LPVOID)clientSocket, 0, NULL);
            if (hThread) {
                CloseHandle(hThread);
            } else {
                closesocket(clientSocket);
            }
        }
    }

    closesocket(listenSocket);
    WSACleanup();
    return 0;
}
