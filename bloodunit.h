#pragma once
#include <string>
#include <ctime>
using namespace std;

struct BloodType {
    string label;

    BloodType() : label("O+") {}
    explicit BloodType(const string& l) : label(l) {}

    bool operator==(const BloodType& other) const { return label == other.label; }
    bool operator==(const string& s) const { return label == s; }
    bool operator!=(const BloodType& other) const { return !(*this == other); }

    string abo() const { return label.substr(0, label.size() - 1); }
    bool rhPositive() const { return !label.empty() && label.back() == '+'; }

    // How many antigens the blood carries. O- has none, so it's the
    // one anybody can take, and the one we try hardest to hold back.
    int universality() const {
        string g = abo();
        int score = (g == "AB") ? 2 : (g == "O") ? 0 : 1;
        return score + (rhPositive() ? 1 : 0);
    }

    bool canDonateTo(const BloodType& r) const {
        if (rhPositive() && !r.rhPositive()) return false;
        string d = abo(), x = r.abo();
        if (d == "O") return true;
        if (d == "A") return x == "A" || x == "AB";
        if (d == "B") return x == "B" || x == "AB";
        return x == "AB";
    }

    static bool isValidLabel(const string& s) {
        static const char* labels[] = {"A+", "A-", "B+", "B-", "AB+", "AB-", "O+", "O-"};
        for (const char* l : labels)
            if (s == l) return true;
        return false;
    }
};

class BloodUnit {
public:
    string    serial;
    BloodType type;
    int       ml;
    time_t    expiry;

    BloodUnit(const string& serial, const string& typeLabel, int ml, int days)
        : serial(serial), type(typeLabel), ml(ml),
          expiry(time(nullptr) + (time_t)days * 86400) {}

    bool isValid() const { return time(nullptr) < expiry; }

    int daysLeft() const {
        return static_cast<int>((expiry - time(nullptr)) / 86400);
    }
};
