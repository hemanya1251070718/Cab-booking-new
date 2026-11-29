#include "RideSecurityPass.h"
#include <cstring>
#include <cstdlib>
#include <sstream>
#include <iomanip>

int RideSecurityPass::totalPassesIssued = 0;

// 1. Default Constructor
RideSecurityPass::RideSecurityPass() : tripID("UNASSIGNED"), otpPin(1000) {
    const char* defaultTok = "SEC-DEFAULT-0000";
    this->securityToken = new char[std::strlen(defaultTok) + 1];
    std::strcpy(this->securityToken, defaultTok);
    totalPassesIssued++;
}

// 2. Parameterized Constructor
RideSecurityPass::RideSecurityPass(const std::string& pTripID, int customPin)
    : tripID(pTripID) {
    if (customPin >= 1000 && customPin <= 9999) {
        this->otpPin = customPin;
    } else {
        // Generate deterministic 4-digit OTP from tripID hash + time variance
        unsigned int hash = 5381;
        for (char c : pTripID) {
            hash = ((hash << 5) + hash) + static_cast<unsigned char>(c);
        }
        this->otpPin = 1000 + static_cast<int>(hash % 9000);
    }

    std::ostringstream oss;
    oss << "OTP-" << this->tripID << "-" << std::hex << std::uppercase << std::setw(4) << std::setfill('0') << (this->otpPin * 31);
    std::string tokenStr = oss.str();

    this->securityToken = new char[tokenStr.length() + 1];
    std::strcpy(this->securityToken, tokenStr.c_str());
    totalPassesIssued++;
}

// 3. Deep Copy Constructor
RideSecurityPass::RideSecurityPass(const RideSecurityPass& other)
    : tripID(other.tripID), otpPin(other.otpPin) {
    if (other.securityToken != nullptr) {
        this->securityToken = new char[std::strlen(other.securityToken) + 1];
        std::strcpy(this->securityToken, other.securityToken);
    } else {
        this->securityToken = nullptr;
    }
    totalPassesIssued++;
}

// 4. Copy Assignment Operator (Rule of Three)
RideSecurityPass& RideSecurityPass::operator=(const RideSecurityPass& other) {
    if (this == &other) {
        return *this; // Self-assignment guard via 'this' pointer
    }

    delete[] this->securityToken; // Free existing resource
    this->tripID = other.tripID;
    this->otpPin = other.otpPin;

    if (other.securityToken != nullptr) {
        this->securityToken = new char[std::strlen(other.securityToken) + 1];
        std::strcpy(this->securityToken, other.securityToken);
    } else {
        this->securityToken = nullptr;
    }
    return *this;
}

// 5. Destructor
RideSecurityPass::~RideSecurityPass() {
    delete[] this->securityToken;
    this->securityToken = nullptr;
}

std::string RideSecurityPass::getTripID() const { return tripID; }
int RideSecurityPass::getOtpPin() const { return otpPin; }
const char* RideSecurityPass::getSecurityToken() const { return securityToken ? securityToken : ""; }
int RideSecurityPass::getTotalPassesIssued() { return totalPassesIssued; }

// Friend Function Implementation
bool verifySecurityPass(const RideSecurityPass& pass, int inputPin) {
    return pass.otpPin == inputPin;
}

std::ostream& operator<<(std::ostream& os, const RideSecurityPass& pass) {
    os << "[SecurityPass Trip=" << pass.tripID
       << " | OTP=" << pass.otpPin
       << " | Token=" << (pass.securityToken ? pass.securityToken : "NONE") << "]";
    return os;
}
