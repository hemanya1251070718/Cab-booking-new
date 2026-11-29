#ifndef TAX_INVOICE_H
#define TAX_INVOICE_H

#include "Trip.h"
#include <string>
#include <iostream>

// ============================================================================
// OOP Concepts Demonstrated:
// - Unit 4: Abstract Base Class (IPrintable) & Pure Virtual Functions
// - Unit 4: Hierarchical / Single Inheritance (StandardTaxInvoice, CorporateGSTInvoice)
// - Unit 5: File Streams (ofstream), Formatted I/O Manipulators (setw, setprecision)
// - Unit 4: Stream Insertion Operator Overloading (operator<<)
// - Unit 2: Static Data Members & Methods (totalInvoicesGenerated)
// ============================================================================

class IPrintable {
public:
    virtual ~IPrintable() {}
    virtual std::string generateFormattedReceipt() const = 0;
    virtual double getNetPayable() const = 0;
};

class StandardTaxInvoice : public IPrintable {
protected:
    Trip tripData;
    std::string invoiceNumber;
    double baseCharge;
    double cgstAmount;
    double sgstAmount;
    double platformFee;
    double netTotal;

    static int totalInvoicesGenerated;

public:
    StandardTaxInvoice(const Trip& trip);
    virtual ~StandardTaxInvoice() {}

    static int getTotalInvoicesGenerated();

    double getBaseCharge() const;
    double getCgstAmount() const;
    double getSgstAmount() const;
    double getPlatformFee() const;
    std::string getInvoiceNumber() const;
    virtual double getNetPayable() const override;

    virtual std::string generateFormattedReceipt() const override;
    bool exportToTextFile(const std::string& directoryPath = ".") const;

    friend std::ostream& operator<<(std::ostream& os, const StandardTaxInvoice& inv);
};

class CorporateGSTInvoice : public StandardTaxInvoice {
private:
    std::string companyGSTIN;
    std::string costCenterCode;

public:
    CorporateGSTInvoice(const Trip& trip, const std::string& gstin = "27AABCC1234D1Z5",
                        const std::string& costCenter = "VIT-PUNE-CORP");

    virtual std::string generateFormattedReceipt() const override;
};

#endif // TAX_INVOICE_H
