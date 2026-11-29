// ===================================================
//  Blood Bank Graph Network
//
//  What it does:
//    A hospital asks for some amount of one blood type. The program
//    finds the nearest blood banks that have it (Dijkstra on the road
//    graph), takes bags from them until the amount is covered, and
//    writes each trip to a log file.
//
//  How:
//    - Hospitals and banks are graph nodes, roads are weighted edges.
//    - Dijkstra picks the nearest bank with a usable bag. If that bank
//      runs out, we skip it and search again for the next nearest.
//    - Same blood type is tried first, then compatible types.
//    - Urgent requests can be queued and are served first.
// ===================================================

#include <iostream>
#include <fstream>
#include <string>
#include <limits>
#include <unordered_set>
#include "Graph.h"
#include "Scheduler.h"
using namespace std;

void printMenu() {
    cout << "\n+--------------------------------------+\n"
         << "|   Blood Bank Graph Network  v1.1     |\n"
         << "+--------------------------------------+\n"
         << "|  1. Dispatch blood now               |\n"
         << "|  2. View all blood bank stock        |\n"
         << "|  3. View graph (adjacency list)      |\n"
         << "|  4. View pending request queue       |\n"
         << "|  5. Process next queued request      |\n"
         << "|  6. View dispatch log                |\n"
         << "|  7. Add a request to the queue       |\n"
         << "|  8. Remove expired blood bags        |\n"
         << "|  0. Exit                             |\n"
         << "+--------------------------------------+\n"
         << "  Choice: ";
}

// Read an int safely. Returns false (and clears the input) on bad input.
bool readInt(int& out) {
    if (cin >> out) return true;
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    return false;
}

// Build the sample network (Addis Ababa area)
Graph* buildGraph() {
    Graph* g = new Graph();

    // Hospitals: id, name, lat, lon, urgency
    g->addNode(new Hospital(1, "St. Paul's Hospital",    9.0192f, 38.7525f, 3));
    g->addNode(new Hospital(2, "Tikur Anbessa Hospital", 9.0105f, 38.7636f, 2));
    g->addNode(new Hospital(3, "MCM General Hospital",   9.0330f, 38.7681f, 1));

    // Blood banks: id, name, lat, lon
    g->addNode(new BloodBank(4, "Central Blood Bank",  9.0254f, 38.7468f));
    g->addNode(new BloodBank(5, "Lideta Blood Center", 9.0022f, 38.7332f));
    g->addNode(new BloodBank(6, "Ethiopian Red Cross Blood Bank (Stadium)", 9.0150f, 38.7562f));

    // Bags: serial, type, ml, days until expiry
    BloodBank* central = static_cast<BloodBank*>(g->nodes.at(4));
    central->addUnit(new BloodUnit("BU-001", "O+",  450, 30));
    central->addUnit(new BloodUnit("BU-002", "A-",  450, 15));
    central->addUnit(new BloodUnit("BU-003", "AB+", 450, 20));
    central->addUnit(new BloodUnit("BU-004", "O-",  450, 42));

    BloodBank* lideta = static_cast<BloodBank*>(g->nodes.at(5));
    lideta->addUnit(new BloodUnit("BU-005", "B+", 450, 25));
    lideta->addUnit(new BloodUnit("BU-006", "O+", 450,  8));
    lideta->addUnit(new BloodUnit("BU-007", "A+", 450, 35));

    BloodBank* bole = static_cast<BloodBank*>(g->nodes.at(6));
    bole->addUnit(new BloodUnit("BU-008", "AB-", 450, 12));
    bole->addUnit(new BloodUnit("BU-009", "B-",  450, 18));
    bole->addUnit(new BloodUnit("BU-010", "O+",  450, 40));

    // Roads (both ways): from, to, km, minutes
    g->addEdge(1, 4, 3.2f, 12);
    g->addEdge(1, 5, 5.8f, 22);
    g->addEdge(2, 4, 2.1f,  8);
    g->addEdge(2, 6, 7.4f, 28);
    g->addEdge(3, 4, 4.0f, 15);
    g->addEdge(3, 6, 6.5f, 24);
    g->addEdge(4, 5, 3.9f, 14);
    g->addEdge(4, 6, 5.1f, 19);
    return g;
}

// Append one delivery to the log file
void saveLog(const string& hospital, const string& bloodType,
             const vector<Node*>& path, const vector<BloodUnit*>& units,
             int travelMin, float distKM) {
    ofstream file("dispatch_log.txt", ios::app);
    if (!file) { cerr << "Could not open log file.\n"; return; }

    int ml = 0;
    for (const BloodUnit* u : units) ml += u->quantityML;

    file << "=== Dispatch Record ===\n"
         << "Hospital  : " << hospital << "\n"
         << "Requested : " << bloodType << "\n"
         << "Delivered : " << units.size() << " bag(s), " << ml << " ml (";
    for (size_t i = 0; i < units.size(); ++i)
        file << units[i]->type.label << (i + 1 < units.size() ? ", " : "");
    file << ")\nRoute     : ";
    for (size_t i = 0; i < path.size(); ++i)
        file << path[i]->name << (i + 1 < path.size() ? " -> " : "");
    file << "\nDistance  : " << distKM << " km\n"
         << "ETA       : " << travelMin << " min\n\n";
}

// Fill a request: find banks one by one (nearest first) until the amount
// is covered or no stock is left. Returns the ml delivered.
int dispatch(Graph& g, Hospital* hosp, const string& type,
             int needML, bool allowSub) {
    BloodType wanted(type);
    hosp->sendRequest(type);

    int remaining = needML, delivered = 0, leg = 0;

    // Same type first, then compatible types
    for (MatchMode mode : {MatchMode::Exact, MatchMode::Substitute}) {
        if (mode == MatchMode::Substitute && !allowSub) break;
        if (remaining <= 0) break;
        if (mode == MatchMode::Substitute)
            cout << "  Exact " << type << " is gone - trying compatible types\n";

        unordered_set<int> usedBanks;   // banks we already took from
        while (remaining > 0) {
            vector<Node*> path;
            try {
                path = g.dijkstra(hosp->id, wanted, mode, usedBanks);
            } catch (const BloodNotFoundException&) {
                break;   // nothing more in this mode
            }

            BloodBank* bank = static_cast<BloodBank*>(path.back());
            vector<BloodUnit*> units = bank->dispense(wanted, mode, remaining);
            usedBanks.insert(bank->id);

            int ml = 0;
            for (const BloodUnit* u : units) ml += u->quantityML;
            remaining -= ml;
            delivered += ml;

            float km  = g.pathDistance(path);
            int   eta = g.pathTravelTime(path);
            cout << "  Leg " << char('A' + leg++) << ": " << bank->name
                 << " -> " << hosp->name << "  " << km << " km, " << eta
                 << " min, " << ml << " ml\n";
            g.printPath(path, type);
            saveLog(hosp->name, type, path, units, eta, km);

            for (BloodUnit* u : units) delete u;   // we own dispensed bags
        }
    }

    if (remaining > 0)
        cout << "  [SHORT] " << remaining << " ml could not be found.\n";
    else
        cout << "  Request complete: " << delivered << " ml delivered.\n";

    hosp->clearRequest();
    return delivered;
}

// Ask for hospital, blood type and amount. Returns false on bad input.
bool askRequest(Graph& g, Hospital*& hosp, string& type, int& ml) {
    cout << "\n  Hospitals:\n";
    for (auto& p : g.nodes)
        if (p.second->getType() == "Hospital") {
            Hospital* h = static_cast<Hospital*>(p.second);
            cout << "    " << h->id << ". " << h->name
                 << "  (urgency " << h->urgencyLevel << ")\n";
        }

    int hid;
    cout << "  Hospital ID: ";
    if (!readInt(hid)) { cout << "  Please enter a number.\n"; return false; }
    auto it = g.nodes.find(hid);
    if (it == g.nodes.end() || it->second->getType() != "Hospital") {
        cout << "  Invalid hospital ID.\n";
        return false;
    }
    hosp = static_cast<Hospital*>(it->second);

    cout << "  Blood type (A+, A-, B+, B-, AB+, AB-, O+, O-): ";
    cin >> type;
    if (!BloodType::isValidLabel(type)) { cout << "  Invalid blood type.\n"; return false; }

    cout << "  Amount in ml: ";
    if (!readInt(ml) || ml <= 0) { cout << "  Enter a positive amount.\n"; return false; }
    return true;
}

int main() {
    cout << "Initialising Blood Bank Graph Network...\n";

    Graph* graph = buildGraph();
    RequestScheduler<BloodRequest> scheduler;

    int choice = -1;
    while (choice != 0) {
        printMenu();
        if (!readInt(choice)) { cout << "  Please enter a number.\n"; choice = -1; continue; }

        if (choice == 1) {
            Hospital* hosp; string type; int ml;
            if (askRequest(*graph, hosp, type, ml))
                dispatch(*graph, hosp, type, ml, true);
        }
        else if (choice == 2) {
            cout << "\n";
            for (auto& p : graph->nodes)
                if (p.second->getType() == "BloodBank")
                    static_cast<BloodBank*>(p.second)->printStock();
        }
        else if (choice == 3) {
            graph->printGraph();
        }
        else if (choice == 4) {
            if (scheduler.isEmpty()) cout << "\n  Queue is empty.\n";
            else scheduler.printQueue();
        }
        else if (choice == 5) {
            if (scheduler.isEmpty()) {
                cout << "\n  No queued requests.\n";
            } else {
                BloodRequest req = scheduler.dequeue();
                cout << "\n  Processing: " << req.hospitalName << " needs "
                     << req.amountML << " ml of " << req.bloodType << "\n";
                Hospital* hosp = static_cast<Hospital*>(graph->nodes.at(req.hospitalID));
                dispatch(*graph, hosp, req.bloodType, req.amountML, req.allowSub);
            }
        }
        else if (choice == 6) {
            ifstream file("dispatch_log.txt");
            if (!file) cout << "\n  No dispatches logged yet.\n";
            else cout << "\n" << file.rdbuf();
        }
        else if (choice == 7) {
            Hospital* hosp; string type; int ml;
            if (askRequest(*graph, hosp, type, ml))
                scheduler.enqueue(BloodRequest(hosp->id, hosp->name, type,
                                               ml, hosp->urgencyLevel, true));
        }
        else if (choice == 8) {
            int total = 0;
            for (auto& p : graph->nodes)
                if (p.second->getType() == "BloodBank")
                    total += static_cast<BloodBank*>(p.second)->removeExpired();
            cout << "\n  Removed " << total << " expired bag(s).\n";
        }
        else if (choice != 0) {
            cout << "  Unknown option.\n";
        }
    }

    cout << "\nShutting down. Freeing graph memory...\n";
    delete graph;   // ~Graph frees nodes, ~BloodBank frees bags
    return 0;
}
