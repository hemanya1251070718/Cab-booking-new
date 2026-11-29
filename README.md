# Cab Express India - Enterprise C++ Smart Urban Mobility Network

An Object-Oriented **Cab Booking & Fleet Management System** built with **100% Pure C++ (C++14 / MinGW GCC)** for core logic, concurrency, binary audit ledgers, and HTTP networking, paired with an **HTML5/CSS3/JavaScript (OpenStreetMap + Leaflet)** web frontend.

---

## 📚 University OOP C++ Syllabus Coverage (Unit 2 – Unit 6)

| Unit | Core C++ Concepts Implemented | Where to Find It |
| :--- | :--- | :--- |
| **Unit 2: Classes & Objects** | Access modifiers, encapsulation, `this` pointer method chaining (`updateContact()`), method overloading, `friend` functions (`auditCustomerAccount()`, `verifySecurityPass()`), `new[]`/`delete[]` dynamic memory recovery, static counters & static methods, forward declarations. | `Person.h`, `Customer.h`, `Cab.h`, `RideSecurityPass.h` |
| **Unit 3: Constructors & Destructors** | Default constructors, parameterized constructors with default arguments, constructor overloading, **Deep Copy Constructor** & Rule-of-Three copy assignment (`RideSecurityPass`), virtual destructors. | `RideSecurityPass.cpp`, `Customer.cpp`, `Driver.cpp` |
| **Unit 4: Inheritance & Polymorphism** | **Single** (`Customer : Person`), **Hierarchical** (`MiniCab`, `SedanCab`, `SUVCab`, `ElectricCab : Cab`), **Multiple** (`Driver : Person, ITelemetryBeacon`), **Multilevel** (`Person -> Driver -> PremiumFleetDriver`), runtime virtual dispatch, and **Operator Overloading** (`<<`, `+`, `==`, `[]`). | `Driver.h`, `PremiumFleetDriver.h`, `ITelemetryBeacon.h`, `Trip.h`, `Cab.h` |
| **Unit 5: File Handling** | `ifstream`, `ofstream`, `fstream`, binary & append file modes (`ios::in \| ios::out \| ios::binary \| ios::app \| ios::ate`), file pointer manipulators (`seekg()`, `seekp()`, `tellg()`, `tellp()`), stream error state checks (`good()`, `fail()`, `bad()`, `eof()`, `clear()`), and RFC-4180 CSV serialization. | `AuditLedger.h`, `AuditLedger.cpp`, `BookingManager.cpp` |
| **Unit 6: Exceptions, Generics & SOLID** | Custom `std::exception` hierarchy (`CabBookingException`, `InsufficientBalanceException`, `NoDriverAvailableException`, `InvalidStateTransitionException`, `FileIOException`), nested `try-catch` with multiple `catch` clauses & `catch(...)`, **Class Templates** (`EntityRegistry<T>`, `CircularAuditBuffer<T, N>`), **Function Templates** (`calculateAverageRating<T>`, `clampValue<T>`), and all 5 SOLID principles. | `Exceptions.h`, `FleetTemplates.h`, `BookingManager.cpp`, `CabWebServer.cpp` |

---

## 🚀 Enterprise Mobility Features

1. **Dynamic Surge Pricing Engine (Strategy Pattern)**:
   - Interchangeable `ISurgeStrategy` implementations (`StandardPricingStrategy`, `PeakDemandSurgeStrategy`, `WeatherSurgeStrategy`, `EcoCarpoolStrategy`) scaling fares dynamically based on live driver supply.
2. **Zero-Emission Electric EV Fleet & VIP Concierge Tier**:
   - `ElectricCab` (`₹40 base + ₹9.5/km`) instantiated via `CabFactory` (Open/Closed Principle).
   - `PremiumFleetDriver` (Multilevel Inheritance) receiving a 1.15x VIP performance bonus.
3. **Smart Carpooling & Ride Cancellation Refunds**:
   - 35% shared-ride savings via Carpool mode.
   - Guarded state transitions and 90% wallet refunds via overloaded `Customer::operator+`.
4. **4-Digit OTP Security Pass (`RideSecurityPass`)**:
   - Deep-copied per-trip security token & deterministic 4-digit OTP issued on dispatch.
5. **Emergency SOS Beacon & Tamper-Evident Binary Audit Ledger**:
   - `ITelemetryBeacon` SOS alert pulls drivers offline and writes immutable `BinaryAuditRecord` structs to `audit_ledger.bin` with random-access `seekg()`/`tellg()` telemetry.
6. **Thread-Safe Native C++ Winsock2 HTTP Server**:
   - Multi-threaded client handlers protected by `std::mutex` and `std::lock_guard` in `BookingManager`.

---

## 🛠️ How to Run

### 1. Web Application (Recommended)
```cmd
start_server.bat
```
Starts `CabWebServer.exe` on port `8080` and opens `http://localhost:8080/`.

### 2. Interactive Console Application & Live OOP Syllabus Diagnostics
```cmd
.\CabBookingApp.exe
```
Select **Option `[4]` (OOP Diagnostics)** in the main menu for a live interactive demonstration of all Unit 2–6 C++ concepts.

### 3. Build from Source (MinGW GCC)
```cmd
build.bat
```
