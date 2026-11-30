#pragma once
#include <string>
#include <vector>
#include <iostream>
#include <algorithm>
#include <stdexcept>
#include "BloodUnit.h"
using namespace std;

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

class Hospital : public Node {
public:
    int    urgency;          // 1 routine, 3 critical
    string pendingRequest;

    Hospital(int id, const string& name, float lat, float lon, int urgency = 1)
        : Node(id, name, lat, lon), urgency(urgency) {}

    string getType() const override { return "Hospital"; }

    void sendRequest(const string& bloodType) {
        pendingRequest = bloodType;
        cout << "[REQUEST] " << name << " needs " << bloodType
             << " (urgency " << urgency << ")\n";
    }

    void clearRequest() { pendingRequest.clear(); }
};

enum class MatchMode { Exact, Substitute };

class BloodBank : public Node {
public:
    vector<BloodUnit*> stock;

    BloodBank(int id, const string& name, float lat, float lon)
        : Node(id, name, lat, lon) {}

    BloodBank(const BloodBank&) = delete;
    BloodBank& operator=(const BloodBank&) = delete;

    ~BloodBank() override {
        for (BloodUnit* u : stock) delete u;
    }

    string getType() const override { return "BloodBank"; }

    void addUnit(BloodUnit* unit) { stock.push_back(unit); }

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

    // Hands over whole bags until the amount is covered, so the total
    // can run a bit over. The caller deletes what comes back.
    vector<BloodUnit*> dispense(const BloodType& wanted, MatchMode mode, int needed) {
        vector<BloodUnit*> candidates;
        for (BloodUnit* u : stock)
            if (usable(u, wanted, mode)) candidates.push_back(u);

        // Most antigens first, so O- is the last thing to leave the shelf.
        // Ties go to whichever bag expires soonest.
        sort(candidates.begin(), candidates.end(),
             [](const BloodUnit* a, const BloodUnit* b) {
                 int sa = a->type.universality();
                 int sb = b->type.universality();
                 if (sa != sb) return sa > sb;
                 return a->expiry < b->expiry;
             });

        vector<BloodUnit*> taken;
        int total = 0;
        for (BloodUnit* u : candidates) {
            if (total >= needed) break;
            taken.push_back(u);
            total += u->ml;
        }

        stock.erase(remove_if(stock.begin(), stock.end(),
                    [&](BloodUnit* u) {
                        return find(taken.begin(), taken.end(), u) != taken.end();
                    }), stock.end());
        return taken;
    }

    int removeExpired() {
        int removed = 0;
        for (auto it = stock.begin(); it != stock.end();) {
            if (!(*it)->isValid()) {
                delete *it;
                it = stock.erase(it);
                ++removed;
            } else {
                ++it;
            }
        }
        return removed;
    }

    void printStock() const {
        cout << "  Stock at " << name << ":\n";
        if (stock.empty()) {
            cout << "    (empty)\n";
            return;
        }
        for (const BloodUnit* u : stock) {
            cout << "    [" << u->serial << "] " << u->type.label
                 << "  " << u->ml << "ml"
                 << "  expires in " << u->daysLeft() << " days"
                 << (u->isValid() ? "" : "  [EXPIRED]") << "\n";
        }
    }
};
