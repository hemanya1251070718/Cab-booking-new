#ifndef CUSTOMER_H
#define CUSTOMER_H

#include "Person.h"
#include <vector>

// ============================================================================
// OOP Pillars Demonstrated:
// - Unit 2: Encapsulation, 'this' pointer chaining, Method Overloading, friend functions.
// - Unit 3: Constructor Overloading (Default, Parameterized, Copy Constructor).
// - Unit 4: Single Inheritance (Customer : Person), Runtime Polymorphism,
//           Compile-time Operator Overloading (operator+, operator<<).
// ============================================================================

class Customer : public Person {
private:
    double walletBalance;
    double rating;
    std::vector<std::string> tripHistoryIDs;

public:
    // Constructors (Constructor Overloading)
    Customer();
    Customer(std::string pId, std::string pName, std::string pPhone, std::string pEmail, double initialWallet = 0.0, double pRating = 5.0);
    Customer(const Customer& other); // Copy Constructor

    // Override pure virtual functions from Person (Runtime Polymorphism)
    void displayProfile() const override;
    std::string getRole() const override { return "Customer"; }

    // --- Fluent 'this' Pointer Method Chaining (Unit 2) ---
    Customer& updateContact(const std::string& newPhone, const std::string& newEmail);

    // --- Encapsulation: Wallet Management ---
    double getWalletBalance() const;
    
    // Method Overloading (Compile-Time Polymorphism)
    void addWalletBalance(double amount);
    void addWalletBalance(double amount, const std::string& paymentMethod);

    bool deductWalletBalance(double amount);

    double getRating() const;
    void updateRating(double newRating);

    void addTripToHistory(const std::string& tripID);
    const std::vector<std::string>& getTripHistoryIDs() const;

    // --- Operator Overloading (Unit 4) ---
    Customer& operator+(double bonusAmount);

    // --- Friend Functions (Unit 2) ---
    friend void auditCustomerAccount(const Customer& customer);
    friend std::ostream& operator<<(std::ostream& os, const Customer& customer);
};

#endif // CUSTOMER_H
