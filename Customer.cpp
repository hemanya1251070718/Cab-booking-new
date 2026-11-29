#include "Customer.h"
#include "Exceptions.h"
#include <iostream>
#include <iomanip>

Customer::Customer()
    : Person(), walletBalance(0.0), rating(5.0) {}

Customer::Customer(std::string pId, std::string pName, std::string pPhone, std::string pEmail, double initialWallet, double pRating)
    : Person(pId, pName, pPhone, pEmail), walletBalance(initialWallet), rating(pRating) {
    if (initialWallet < 0.0) {
        throw InvalidInputException("Wallet", "Initial wallet balance cannot be negative.");
    }
}

Customer::Customer(const Customer& other)
    : Person(other.id, other.name, other.phone, other.email, other.password),
      walletBalance(other.walletBalance), rating(other.rating),
      tripHistoryIDs(other.tripHistoryIDs) {}

Customer& Customer::updateContact(const std::string& newPhone, const std::string& newEmail) {
    this->setPhone(newPhone);
    this->setEmail(newEmail);
    return *this; // Explicit 'this' pointer return for method chaining
}

void Customer::displayProfile() const {
    std::cout << "\n=========================================\n";
    std::cout << "          CUSTOMER PROFILE               \n";
    std::cout << "=========================================\n";
    std::cout << " ID:             " << id << "\n";
    std::cout << " Name:           " << name << "\n";
    std::cout << " Phone:          " << phone << "\n";
    std::cout << " Email:          " << email << "\n";
    std::cout << " Wallet Balance: Rs " << std::fixed << std::setprecision(2) << walletBalance << "\n";
    std::cout << " Rating:         " << rating << " / 5.0\n";
    std::cout << " Total Trips:    " << tripHistoryIDs.size() << "\n";
    std::cout << "=========================================\n";
}

double Customer::getWalletBalance() const {
    return walletBalance;
}

// Compile-Time Polymorphism (Method Overloading: Version 1)
void Customer::addWalletBalance(double amount) {
    if (amount <= 0.0) {
        throw InvalidInputException("Wallet Deposit", "Amount to deposit must be positive.");
    }
    walletBalance += amount;
}

// Compile-Time Polymorphism (Method Overloading: Version 2 with payment method)
void Customer::addWalletBalance(double amount, const std::string& paymentMethod) {
    if (amount <= 0.0) {
        throw InvalidInputException("Wallet Deposit", "Amount to deposit must be positive.");
    }
    walletBalance += amount;
    std::cout << "[Payment Gateway] Recharged Rs " << amount << " via " << paymentMethod << " successfully.\n";
}

bool Customer::deductWalletBalance(double amount) {
    if (amount > walletBalance) {
        throw InsufficientBalanceException(amount, walletBalance);
    }
    walletBalance -= amount;
    return true;
}

double Customer::getRating() const {
    return rating;
}

void Customer::updateRating(double newRating) {
    if (newRating < 1.0 || newRating > 5.0) {
        throw InvalidInputException("Rating", "Rating must be between 1.0 and 5.0");
    }
    // Simple running average estimation
    rating = (rating + newRating) / 2.0;
}

void Customer::addTripToHistory(const std::string& tripID) {
    tripHistoryIDs.push_back(tripID);
}

const std::vector<std::string>& Customer::getTripHistoryIDs() const {
    return tripHistoryIDs;
}

// Operator Overloading: customer + bonusAmount adds funds to wallet
Customer& Customer::operator+(double bonusAmount) {
    this->addWalletBalance(bonusAmount);
    return *this;
}

// Friend Function: Direct access to private wallet & rating fields for Admin Audit
void auditCustomerAccount(const Customer& customer) {
    std::cout << "[FRIEND AUDIT] Customer=" << customer.id
              << " | Name=" << customer.name
              << " | Wallet=Rs " << std::fixed << std::setprecision(2) << customer.walletBalance
              << " | Rides=" << customer.tripHistoryIDs.size() << "\n";
}

// Friend Operator<<: Stream output
std::ostream& operator<<(std::ostream& os, const Customer& customer) {
    os << "[Customer: " << customer.id << " | " << customer.name
       << " | Wallet: Rs " << std::fixed << std::setprecision(2) << customer.walletBalance
       << " | Rating: " << std::fixed << std::setprecision(1) << customer.rating << "]";
    return os;
}
