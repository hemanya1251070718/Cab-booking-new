#include "AuditLedger.h"
#include "Exceptions.h"
#include <cstring>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <algorithm>

void AuditLedger::copySafe(char* dest, const std::string& src, size_t maxLen) {
    std::memset(dest, 0, maxLen);
    std::strncpy(dest, src.c_str(), maxLen - 1);
}

std::string AuditLedger::currentTimestamp() {
    std::time_t now = std::time(nullptr);
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
    return std::string(buf);
}

AuditLedger::AuditLedger(const std::string& binPath, const std::string& logPath)
    : binaryFilePath(binPath), textLogPath(logPath) {}

std::streampos AuditLedger::appendRecord(const std::string& eventType,
                                         const std::string& referenceID,
                                         const std::string& actorID,
                                         double amount,
                                         double surgeMultiplier) {
    BinaryAuditRecord rec;
    copySafe(rec.eventType, eventType, sizeof(rec.eventType));
    copySafe(rec.referenceID, referenceID, sizeof(rec.referenceID));
    copySafe(rec.actorID, actorID, sizeof(rec.actorID));
    rec.amount = amount;
    rec.surgeMultiplier = surgeMultiplier;
    copySafe(rec.timestamp, currentTimestamp(), sizeof(rec.timestamp));

    // 1. Open binary file using ios::out | ios::binary | ios::app
    std::ofstream binOut(binaryFilePath, std::ios::out | std::ios::binary | std::ios::app);
    if (!binOut.is_open() || !binOut.good()) {
        throw FileIOException(binaryFilePath, "Failed to open binary audit ledger for appending.");
    }

    binOut.seekp(0, std::ios::end);
    std::streampos offsetBeforeWrite = binOut.tellp();

    binOut.write(reinterpret_cast<const char*>(&rec), sizeof(BinaryAuditRecord));
    if (binOut.fail() || binOut.bad()) {
        binOut.clear();
        binOut.close();
        throw FileIOException(binaryFilePath, "Binary stream write failure detected.");
    }
    binOut.close();

    // 2. Append human-readable entry to sequential text log (ios::out | ios::app)
    std::ofstream txtOut(textLogPath, std::ios::out | std::ios::app);
    if (txtOut.is_open() && txtOut.good()) {
        txtOut << "[" << rec.timestamp << "] "
               << std::left << std::setw(10) << rec.eventType
               << " | Ref=" << std::setw(10) << rec.referenceID
               << " | Actor=" << std::setw(10) << rec.actorID
               << " | Amount=Rs " << std::fixed << std::setprecision(2) << rec.amount
               << " | Surge=" << std::setprecision(2) << rec.surgeMultiplier << "x"
               << " | Offset=" << offsetBeforeWrite << "\n";
        txtOut.close();
    }

    return offsetBeforeWrite;
}

std::streampos AuditLedger::getBinaryFileSizeBytes() const {
    std::ifstream binIn(binaryFilePath, std::ios::in | std::ios::binary | std::ios::ate);
    if (!binIn.is_open()) {
        return 0;
    }
    std::streampos size = binIn.tellg();
    binIn.close();
    return (size >= 0) ? size : std::streampos(0);
}

size_t AuditLedger::getTotalBinaryRecords() const {
    std::streampos bytes = getBinaryFileSizeBytes();
    if (bytes <= 0) return 0;
    return static_cast<size_t>(bytes) / sizeof(BinaryAuditRecord);
}

BinaryAuditRecord AuditLedger::readRecordAtIndex(size_t index) const {
    std::ifstream binIn(binaryFilePath, std::ios::in | std::ios::binary);
    if (!binIn.is_open()) {
        throw FileIOException(binaryFilePath, "Cannot open binary ledger for reading.");
    }

    size_t total = getTotalBinaryRecords();
    if (index >= total) {
        binIn.close();
        throw FileIOException(binaryFilePath, "Record index out of bounds.");
    }

    // Random-access file pointer seek using seekg()
    std::streamoff byteOffset = static_cast<std::streamoff>(index * sizeof(BinaryAuditRecord));
    binIn.seekg(byteOffset, std::ios::beg);

    BinaryAuditRecord rec;
    std::memset(&rec, 0, sizeof(BinaryAuditRecord));
    binIn.read(reinterpret_cast<char*>(&rec), sizeof(BinaryAuditRecord));

    if (binIn.eof() || binIn.fail()) {
        binIn.clear(); // Demonstrate error state reset
        binIn.close();
        throw FileIOException(binaryFilePath, "Failed reading record at requested seekg offset.");
    }
    binIn.close();
    return rec;
}

std::vector<BinaryAuditRecord> AuditLedger::readRecentRecords(size_t maxCount) const {
    std::vector<BinaryAuditRecord> results;
    size_t total = getTotalBinaryRecords();
    if (total == 0) return results;

    size_t countToRead = std::min(total, maxCount);
    size_t startIdx = total - countToRead;

    std::ifstream binIn(binaryFilePath, std::ios::in | std::ios::binary);
    if (!binIn.is_open() || !binIn.good()) {
        return results;
    }

    // Seek directly to startIdx record using seekg()
    binIn.seekg(static_cast<std::streamoff>(startIdx * sizeof(BinaryAuditRecord)), std::ios::beg);

    for (size_t i = 0; i < countToRead; ++i) {
        BinaryAuditRecord rec;
        if (binIn.read(reinterpret_cast<char*>(&rec), sizeof(BinaryAuditRecord))) {
            results.push_back(rec);
        } else {
            if (binIn.eof() || binIn.fail()) {
                binIn.clear();
            }
            break;
        }
    }
    binIn.close();
    return results;
}

std::string AuditLedger::verifyStreamIntegrity() const {
    std::fstream fs(binaryFilePath, std::ios::in | std::ios::out | std::ios::binary);
    if (!fs.is_open()) {
        return "Ledger uninitialized (no transactions logged yet)";
    }
    fs.seekg(0, std::ios::end);
    std::streampos endPos = fs.tellg();
    bool isGood = fs.good();
    bool isBad = fs.bad();
    fs.clear();
    fs.close();

    std::ostringstream oss;
    oss << "Stream OK [good=" << (isGood ? "true" : "false")
        << ", bad=" << (isBad ? "true" : "false")
        << ", bytes=" << endPos
        << ", records=" << (static_cast<size_t>(endPos) / sizeof(BinaryAuditRecord)) << "]";
    return oss.str();
}
