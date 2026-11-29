#ifndef PERSON_H
#define PERSON_H

#include <string>
#include <iostream>

// ============================================================================
// OOP Pillar Demonstrated: ABSTRACTION, ENCAPSULATION & STATIC MEMBERS
// - Forward Declaration: BookingManager declared prior to class definition.
// - Abstraction: Person is an abstract base class with pure virtual functions.
// - Encapsulation: Protected data members with public getters and setters.
// - Static Counter: Tracks total Person-derived entities created in memory.
// ============================================================================

class BookingManager; // Forward declaration (Unit 2)

class Person {
protected:
    std::string id;
    std::string name;
    std::string phone;
    std::string email;
    std::string password;
    static int totalUsersCreated;

public:
    // Default Constructor (Constructor Overloading - Unit 3)
    Person();

    // Parameterized Constructor with Default Argument
    Person(std::string pId, std::string pName, std::string pPhone, std::string pEmail, std::string pPassword = "pass123");

    // Virtual Destructor (essential for polymorphic base classes)
    virtual ~Person() = default;

    // --- Pure Virtual Functions (Abstraction) ---
    virtual void displayProfile() const = 0;
    virtual std::string getRole() const = 0;

    // --- Static Method (Unit 2) ---
    static int getTotalUsersCreated();

    // --- Operator Overloading (Unit 4) ---
    bool operator==(const Person& other) const;

    // --- Getters & Setters (Encapsulation) ---
    std::string getId() const;
    std::string getName() const;
    std::string getPhone() const;
    std::string getEmail() const;
    std::string getPassword() const;

    void setName(const std::string& newName);
    void setPhone(const std::string& newPhone);
    void setEmail(const std::string& newEmail);
    void setPassword(const std::string& newPassword);
};

#endif // PERSON_H
