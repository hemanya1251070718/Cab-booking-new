#ifndef AUDITLEDGER_H
#define AUDITLEDGER_H

#include <string>
#include <vector>
#include <fstream>
#include <cstdint>

// ============================================================================
// OOP Syllabus Unit 5: FILE HANDLING (Binary & Sequential Streams)
// - Stream Classes: std::ifstream, std::ofstream, std::fstream
// - File Modes & Combinations: ios::in | ios::out | ios::binary | ios::app | ios::ate
// - File Pointers & Manipulators: seekg(), seekp(), tellg(), tellp()
// - Stream Error Handling: is_open(), good(), fail(), bad(), eof(), clear()
// ============================================================================

struct BinaryAuditRecord {
    char eventType[16];
    char referenceID[16];
    char actorID[16];
    double amount;
    double surgeMultiplier;
    char timestamp[32];
};

class AuditLedger {
private:
    std::string binaryFilePath;
    std::string textLogPath;

    static void copySafe(char* dest, const std::string& src, size_t maxLen);
    static std::string currentTimestamp();

public:
    explicit AuditLedger(const std::string& binPath = "audit_ledger.bin",
                         const std::string& logPath = "system_audit.log");

    // Appends binary record & text audit log; returns byte offset via tellp()
    std::streampos appendRecord(const std::string& eventType,
                                const std::string& referenceID,
                                const std::string& actorID,
                                double amount,
                                double surgeMultiplier = 1.0);

    // Random-access read using seekg() and tellg()
    BinaryAuditRecord readRecordAtIndex(size_t index) const;
    std::vector<BinaryAuditRecord> readRecentRecords(size_t maxCount = 15) const;

    // File pointer telemetry
    std::streampos getBinaryFileSizeBytes() const;
    size_t getTotalBinaryRecords() const;

    // Stream health check using good(), fail(), bad(), eof(), clear()
    std::string verifyStreamIntegrity() const;
};

#endif // AUDITLEDGER_H
