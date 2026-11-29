#pragma once
#include <string>
#include <vector>
#include <iostream>
#include <algorithm>
#include <stdexcept>
#include "BloodUnit.h"
using namespace std;

// Node: base class for every place on the map (hospital or blood bank).
// getType() is pure virtual, so each subclass must say what it is.
class Node {
public:
    int    id;
    string name;
    float  lat, lon;

    Node(int id, const string& name, float lat, float lon)
        : id(id), name(name), lat(lat), lon(lon) {}

    virtual string getType() const = 0;
    virtual ~Node() {}
};

// Hospital: sends blood requests. urgency 1 = routine, 3 = critical.
class Hospital : public Node {
public:
    int    urgencyLevel;
    string pendingRequest;   // blood type being requested, "" if none

    Hospital(int id, const string& name, float lat, float lon, int urgency = 1)
        : Node(id, name, lat, lon), urgencyLevel(urgency) {}

    string getType() const override { return "Hospital"; }

    void sendRequest(const string& bloodType) {
        pendingRequest = bloodType;
        cout << "[REQUEST] " << name << " needs " << bloodType
             << " (urgency " << urgencyLevel << ")\n";
    }
    void clearRequest() { pendingRequest = ""; }
};

// How a bank's bags are matched to a request:
//   Exact      = same blood type only
//   Substitute = a different but compatible type
enum class MatchMode { Exact, Substitute };

// BloodBank: owns a list of BloodUnit pointers (freed in the destructor).
class BloodBank : public Node {
public:
    vector<BloodUnit*> stock;

    BloodBank(int id, const string& name, float lat, float lon)
        : Node(id, name, lat, lon) {}

    // Owning raw pointers, so copying would double-delete
    BloodBank(const BloodBank&) = delete;
    BloodBank& operator=(const BloodBank&) = delete;

    ~BloodBank() override {
        for (BloodUnit* u : stock) delete u;
    }

    void addUnit(BloodUnit* unit) { stock.push_back(unit); }

    string getType() const override { return "BloodBank"; }

    // Is this bag usable for the request in the given mode?
    static bool usable(const BloodUnit* u, const BloodType& wanted, MatchMode mode) {
        if (!u->isValid()) return false;
        if (mode == MatchMode::Exact) return u->type == wanted;
        return u->type != wanted && u->type.canDonateTo(wanted);
    }

    bool hasUsable(const BloodType& wanted, MatchMode mode) const {
        for (const BloodUnit* u : stock)
            if (usable(u, wanted, mode)) return true;
        return false;
    }

    // Take bags until needML is covered. Whole bags only, so the total
    // can slightly exceed needML. Least-universal types go first and the
    // soonest-to-expire bag goes first. The caller must delete the bags.
    vector<BloodUnit*> dispense(const BloodType& wanted, MatchMode mode, int needML) {
        vector<BloodUnit*> candidates;
        for (BloodUnit* u : stock)
            if (usable(u, wanted, mode)) candidates.push_back(u);

        sort(candidates.begin(), candidates.end(),
             [](const BloodUnit* a, const BloodUnit* b) {
                 int sa = a->type.antigenScore(), sb = b->type.antigenScore();
                 if (sa != sb) return sa < sb;
                 return a->expiryDate < b->expiryDate;
             });

        vector<BloodUnit*> taken;
        int sum = 0;
        for (BloodUnit* u : candidates) {
            if (sum >= needML) break;
            taken.push_back(u);
            sum += u->quantityML;
        }
        // Remove the taken bags from stock (ownership moves to the caller)
        stock.erase(remove_if(stock.begin(), stock.end(),
                    [&](BloodUnit* u) {
                        return find(taken.begin(), taken.end(), u) != taken.end();
                    }), stock.end());
        return taken;
    }

    // Delete expired bags, return how many were removed
    int removeExpired() {
        int removed = 0;
        for (auto it = stock.begin(); it != stock.end();) {
            if (!(*it)->isValid()) { delete *it; it = stock.erase(it); ++removed; }
            else ++it;
        }
        return removed;
    }

    void printStock() const {
        cout << "  Stock at " << name << ":\n";
        if (stock.empty()) { cout << "    (empty)\n"; return; }
        for (const BloodUnit* u : stock) {
            cout << "    [" << u->serialID << "] " << u->type.label
                 << "  " << u->quantityML << "ml"
                 << "  expires in " << u->daysRemaining() << " days"
                 << (u->isValid() ? "" : "  [EXPIRED]") << "\n";
        }
    }
};
