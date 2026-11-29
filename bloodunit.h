#pragma once
#include <string>
#include <ctime>
using namespace std;

// BloodType: a label such as "A+" or "O-" plus the donation rules.
// How: a donor is safe if every antigen on its cells (A, B, Rh) is
// also present in the recipient.
struct BloodType {
    string label;

    BloodType() : label("O+") {}
    explicit BloodType(const string& l) : label(l) {}

    bool operator==(const BloodType& other) const { return label == other.label; }
    bool operator==(const string& s) const { return label == s; }
    bool operator!=(const BloodType& other) const { return !(*this == other); }

    // "A", "B", "AB" or "O"
    string abo() const { return label.substr(0, label.size() - 1); }
    bool rhPositive() const { return !label.empty() && label.back() == '+'; }

    // Lower score = more universal donor. Used to spare O- when we can.
    int antigenScore() const {
        string g = abo();
        int score = (g == "AB") ? 2 : (g == "O") ? 0 : 1;
        return score + (rhPositive() ? 1 : 0);
    }

    // Can this donor type safely give to the recipient type?
    bool canDonateTo(const BloodType& r) const {
        if (rhPositive() && !r.rhPositive()) return false;   // Rh+ never to Rh-
        string d = abo(), x = r.abo();
        if (d == "O")  return true;                          // O gives to every group
        if (d == "A")  return x == "A" || x == "AB";
        if (d == "B")  return x == "B" || x == "AB";
        return x == "AB";                                    // AB gives only to AB
    }

    // Reject typos like "C+" or "A" before they reach the graph
    static bool isValidLabel(const string& s) {
        static const char* ok[] = {"A+","A-","B+","B-","AB+","AB-","O+","O-"};
        for (const char* t : ok) if (s == t) return true;
        return false;
    }
};

// BloodUnit: one physical bag of blood with a type, size and expiry date.
class BloodUnit {
public:
    string    serialID;
    BloodType type;
    int       quantityML;
    time_t    expiryDate;   // Unix timestamp

    BloodUnit(const string& id, const string& typeLabel,
              int qty, int daysUntilExpiry)
        : serialID(id), type(typeLabel), quantityML(qty),
          expiryDate(time(nullptr) + (time_t)daysUntilExpiry * 86400) {}

    bool isValid() const { return time(nullptr) < expiryDate; }

    // Negative means already expired
    int daysRemaining() const {
        return static_cast<int>((expiryDate - time(nullptr)) / 86400);
    }
};
