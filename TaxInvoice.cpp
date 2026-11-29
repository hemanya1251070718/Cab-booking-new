#include "TaxInvoice.h"
#include <sstream>
#include <iomanip>
#include <fstream>
#include <cmath>

int StandardTaxInvoice::totalInvoicesGenerated = 0;

StandardTaxInvoice::StandardTaxInvoice(const Trip& trip)
    : tripData(trip) {
    totalInvoicesGenerated++;
    invoiceNumber = "INV-" + trip.getTripID();

    // Reverse-calculate GST breakdown from total trip fare:
    // Total = Base + PlatformFee (Rs 15) + 5% GST (2.5% CGST + 2.5% SGST)
    double total = trip.getFare();
    if (total <= 0.0) {
        baseCharge = 0.0;
        platformFee = 0.0;
        cgstAmount = 0.0;
        sgstAmount = 0.0;
        netTotal = 0.0;
    } else {
        platformFee = (total > 30.0) ? 15.0 : 0.0;
        double taxable = (total - platformFee) / 1.05;
        if (taxable < 0.0) taxable = total / 1.05;
        baseCharge = std::round(taxable * 100.0) / 100.0;
        double gstTotal = total - platformFee - baseCharge;
        if (gstTotal < 0.0) gstTotal = 0.0;
        cgstAmount = std::round((gstTotal / 2.0) * 100.0) / 100.0;
        sgstAmount = std::round((gstTotal - cgstAmount) * 100.0) / 100.0;
        netTotal = total;
    }
}

int StandardTaxInvoice::getTotalInvoicesGenerated() {
    return totalInvoicesGenerated;
}

double StandardTaxInvoice::getBaseCharge() const { return baseCharge; }
double StandardTaxInvoice::getCgstAmount() const { return cgstAmount; }
double StandardTaxInvoice::getSgstAmount() const { return sgstAmount; }
double StandardTaxInvoice::getPlatformFee() const { return platformFee; }
std::string StandardTaxInvoice::getInvoiceNumber() const { return invoiceNumber; }
double StandardTaxInvoice::getNetPayable() const { return netTotal; }

std::ostream& operator<<(std::ostream& os, const StandardTaxInvoice& inv) {
    os << std::fixed << std::setprecision(2);
    os << "==================================================\n";
    os << "            CABEXPRESS OFFICIAL TAX INVOICE       \n";
    os << "==================================================\n";
    os << std::left << std::setw(20) << "Invoice No:" << inv.invoiceNumber << "\n";
    os << std::left << std::setw(20) << "Trip ID:" << inv.tripData.getTripID() << "\n";
    os << std::left << std::setw(20) << "Date/Time:" << inv.tripData.getTimestamp() << "\n";
    os << std::left << std::setw(20) << "Status:" << inv.tripData.getStatusString() << "\n";
    os << "--------------------------------------------------\n";
    os << std::left << std::setw(20) << "Passenger:" << inv.tripData.getCustomerName()
       << " (" << inv.tripData.getCustomerID() << ")\n";
    os << std::left << std::setw(20) << "Driver:" << inv.tripData.getDriverName()
       << " (" << inv.tripData.getDriverID() << ")\n";
    os << std::left << std::setw(20) << "Vehicle:" << inv.tripData.getCabType()
       << " [" << inv.tripData.getCabPlate() << "]\n";
    os << "--------------------------------------------------\n";
    os << std::left << std::setw(20) << "Pickup:" << inv.tripData.getPickupLocation() << "\n";
    os << std::left << std::setw(20) << "Dropoff:" << inv.tripData.getDropLocation() << "\n";
    os << std::left << std::setw(20) << "Distance:" << inv.tripData.getDistanceKm() << " km\n";
    os << std::left << std::setw(20) << "Surge Factor:" << inv.tripData.getSurgeMultiplier() << "x\n";
    if (inv.tripData.getIsCarpool()) {
        os << std::left << std::setw(20) << "Ride Mode:" << "Carpool Shared (30% Discount)\n";
    }
    os << "--------------------------------------------------\n";
    os << std::left << std::setw(32) << "Ride Base & Distance Charge"
       << std::right << std::setw(10) << "Rs." << std::setw(8) << inv.baseCharge << "\n";
    os << std::left << std::setw(32) << "Platform & Tech Fee"
       << std::right << std::setw(10) << "Rs." << std::setw(8) << inv.platformFee << "\n";
    os << std::left << std::setw(32) << "CGST (2.5%)"
       << std::right << std::setw(10) << "Rs." << std::setw(8) << inv.cgstAmount << "\n";
    os << std::left << std::setw(32) << "SGST (2.5%)"
       << std::right << std::setw(10) << "Rs." << std::setw(8) << inv.sgstAmount << "\n";
    os << "==================================================\n";
    os << std::left << std::setw(32) << "TOTAL PAID (INR)"
       << std::right << std::setw(10) << "Rs." << std::setw(8) << inv.netTotal << "\n";
    os << "==================================================\n";
    os << "  Thank you for riding with CabExpress Pune!      \n";
    return os;
}

std::string StandardTaxInvoice::generateFormattedReceipt() const {
    std::ostringstream oss;
    oss << *this;
    return oss.str();
}

bool StandardTaxInvoice::exportToTextFile(const std::string& directoryPath) const {
    std::string filename = directoryPath + "/receipt_" + tripData.getTripID() + ".txt";
    std::ofstream outFile(filename, std::ios::out | std::ios::trunc);
    if (!outFile.is_open()) return false;
    outFile << *this;
    outFile.close();
    return true;
}

CorporateGSTInvoice::CorporateGSTInvoice(const Trip& trip, const std::string& gstin,
                                         const std::string& costCenter)
    : StandardTaxInvoice(trip), companyGSTIN(gstin), costCenterCode(costCenter) {}

std::string CorporateGSTInvoice::generateFormattedReceipt() const {
    std::ostringstream oss;
    oss << static_cast<const StandardTaxInvoice&>(*this);
    oss << "--------------------------------------------------\n";
    oss << "Corporate GSTIN: " << companyGSTIN << "\n";
    oss << "Cost Center    : " << costCenterCode << "\n";
    oss << "Input Tax Credit Eligible: YES\n";
    oss << "==================================================\n";
    return oss.str();
}
