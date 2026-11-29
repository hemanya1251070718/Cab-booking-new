#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <iostream>
#include <string>
#include <exception>

// ============================================================================
// OOP Pillar Demonstrated: EXCEPTION HANDLING (CUSTOM EXCEPTIONS)
// Provides structured, meaningful error reporting throughout the application.
// ============================================================================

// Base Custom Exception
class CabBookingException : public std::exception {
protected:
    std::string message;
public:
    explicit CabBookingException(const std::string& msg) : message(msg) {}
    virtual const char* what() const noexcept override {
        return message.c_str();
    }
};

// Exception for Insufficient Wallet Balance
class InsufficientBalanceException : public CabBookingException {
public:
    explicit InsufficientBalanceException(double required, double available)
        : CabBookingException("Insufficient balance! Required: Rs " + std::to_string(required) + 
                              ", Available: Rs " + std::to_string(available)) {}
};

// Exception when no driver or cab is available
class NoDriverAvailableException : public CabBookingException {
public:
    explicit NoDriverAvailableException(const std::string& cabType)
        : CabBookingException("No available driver found for cab category: " + cabType) {}
};

// Exception for invalid input or phone/data validation
class InvalidInputException : public CabBookingException {
public:
    explicit InvalidInputException(const std::string& field, const std::string& reason)
        : CabBookingException("Invalid input for [" + field + "]: " + reason) {}
};

// Exception for illegal ride lifecycle state transitions
class InvalidStateTransitionException : public CabBookingException {
public:
    explicit InvalidStateTransitionException(const std::string& fromState, const std::string& toState)
        : CabBookingException("Illegal ride state transition from [" + fromState + "] to [" + toState + "]") {}
};

// Exception for File I/O & stream errors (Unit 5 & 6)
class FileIOException : public CabBookingException {
public:
    explicit FileIOException(const std::string& filename, const std::string& reason)
        : CabBookingException("File I/O Error on [" + filename + "]: " + reason) {}
};

#endif // EXCEPTIONS_H
