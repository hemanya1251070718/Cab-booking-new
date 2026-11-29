#ifndef RIDESECURITYPASS_H
#define RIDESECURITYPASS_H

#include <string>
#include <iostream>

// ============================================================================
// OOP Pillars Demonstrated:
// - Unit 2: Dynamic memory allocation ('new[]') and recovery ('delete[]'),
//           'this' keyword, friend functions, static tracking counter.
// - Unit 3: Default Constructor, Parameterized Constructor with default args,
//           Constructor Overloading, Deep Copy Constructor, Destructor.
// - Unit 4: Operator Overloading (copy assignment operator=, operator<<).
// ============================================================================

class RideSecurityPass {
private:
    std::string tripID;
    int otpPin;
    char* securityToken; // Dynamically allocated C-string for Deep Copy demo
    static int totalPassesIssued;

public:
    // 1. Default Constructor
    RideSecurityPass();

    // 2. Parameterized Constructor with Default Argument (Constructor Overloading)
    RideSecurityPass(const std::string& pTripID, int customPin = 0);

    // 3. Deep Copy Constructor (Prevents shallow copy / double-free bugs)
    RideSecurityPass(const RideSecurityPass& other);

    // 4. Copy Assignment Operator (Rule of Three + 'this' pointer guard)
    RideSecurityPass& operator=(const RideSecurityPass& other);

    // 5. Destructor (Explicit memory recovery with delete[])
    ~RideSecurityPass();

    // Accessors
    std::string getTripID() const;
    int getOtpPin() const;
    const char* getSecurityToken() const;
    static int getTotalPassesIssued();

    // Friend functions for secure verification and stream printing
    friend bool verifySecurityPass(const RideSecurityPass& pass, int inputPin);
    friend std::ostream& operator<<(std::ostream& os, const RideSecurityPass& pass);
};

#endif // RIDESECURITYPASS_H
