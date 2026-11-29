#ifndef FLEETTEMPLATES_H
#define FLEETTEMPLATES_H

#include "Exceptions.h"
#include <vector>
#include <memory>
#include <string>
#include <iostream>
#include <algorithm>

// ============================================================================
// OOP Syllabus Unit 6: GENERIC PROGRAMMING (Class & Function Templates)
// - Class Template 1: EntityRegistry<T> with operator[] subscript overloading.
// - Class Template 2: CircularAuditBuffer<T, Capacity> (Non-type template param).
// - Function Templates: calculateAverageRating<T>, clampValue<T>, printEntityBatch<T>.
// ============================================================================

template <typename T>
class EntityRegistry {
private:
    std::vector<std::shared_ptr<T>> items;

public:
    void add(const std::shared_ptr<T>& item) {
        if (!item) {
            throw InvalidInputException("EntityRegistry", "Cannot register null pointer.");
        }
        items.push_back(item);
    }

    size_t count() const {
        return items.size();
    }

    std::shared_ptr<T> findById(const std::string& id) const {
        for (const auto& item : items) {
            if (item && item->getId() == id) {
                return item;
            }
        }
        return nullptr;
    }

    template <typename Predicate>
    std::vector<std::shared_ptr<T>> filter(Predicate pred) const {
        std::vector<std::shared_ptr<T>> matched;
        for (const auto& item : items) {
            if (item && pred(*item)) {
                matched.push_back(item);
            }
        }
        return matched;
    }

    // Operator Overloading: subscript operator[] (Unit 4 + Unit 6)
    const std::shared_ptr<T>& operator[](size_t index) const {
        if (index >= items.size()) {
            throw InvalidInputException("EntityRegistry", "Index out of range.");
        }
        return items[index];
    }

    const std::vector<std::shared_ptr<T>>& getAll() const {
        return items;
    }

    void clear() {
        items.clear();
    }
};

// Class Template with Non-Type Template Parameter (Unit 6)
template <typename T, size_t Capacity = 32>
class CircularAuditBuffer {
private:
    std::vector<T> buffer;
    size_t head;
    size_t totalInserted;

public:
    CircularAuditBuffer() : head(0), totalInserted(0) {
        buffer.reserve(Capacity);
    }

    void push(const T& item) {
        if (buffer.size() < Capacity) {
            buffer.push_back(item);
        } else {
            buffer[head] = item;
            head = (head + 1) % Capacity;
        }
        totalInserted++;
    }

    size_t size() const { return buffer.size(); }
    size_t getTotalInserted() const { return totalInserted; }
    size_t getCapacity() const { return Capacity; }

    std::vector<T> getRecentItems() const {
        return buffer;
    }
};

// --- Function Templates (Unit 6) ---

template <typename T>
double calculateAverageRating(const std::vector<std::shared_ptr<T>>& entities) {
    if (entities.empty()) return 0.0;
    double sum = 0.0;
    size_t validCount = 0;
    for (const auto& e : entities) {
        if (e) {
            sum += e->getRating();
            validCount++;
        }
    }
    return (validCount > 0) ? (sum / static_cast<double>(validCount)) : 0.0;
}

template <typename T>
T clampValue(T value, T minVal, T maxVal) {
    if (value < minVal) return minVal;
    if (value > maxVal) return maxVal;
    return value;
}

template <typename T>
void printEntityBatch(const std::vector<std::shared_ptr<T>>& entities, const std::string& headerTitle) {
    std::cout << "\n--- " << headerTitle << " (Count: " << entities.size() << ") ---\n";
    for (const auto& entity : entities) {
        if (entity) {
            std::cout << "  " << *entity << "\n";
        }
    }
}

#endif // FLEETTEMPLATES_H
