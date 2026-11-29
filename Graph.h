#pragma once
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <queue>
#include <limits>
#include <iostream>
#include <algorithm>
#include <exception>
#include <string>
#include "Node.h"
using namespace std;

// Thrown when no reachable bank has a usable bag
class BloodNotFoundException : public exception {
    string msg;
public:
    explicit BloodNotFoundException(const string& type)
        : msg("No reachable blood bank has usable blood of type: " + type) {}
    const char* what() const noexcept override { return msg.c_str(); }
};

// Edge: a road between two nodes (distance in km, time in minutes)
struct Edge {
    int   fromID, toID;
    float distanceKM;
    int   travelTimeMin;

    Edge(int f, int t, float d, int tt)
        : fromID(f), toID(t), distanceKM(d), travelTimeMin(tt) {}
};

// Graph: nodes in an unordered_map (fast lookup by ID) and roads in an
// adjacency list. Dijkstra finds the nearest bank that can help.
class Graph {
public:
    unordered_map<int, Node*> nodes;
    unordered_map<int, vector<Edge>> adj;

    Graph() = default;
    // The graph owns raw pointers, so copying is not allowed
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    ~Graph() {
        for (auto& p : nodes) delete p.second;
    }

    void addNode(Node* node) {
        nodes[node->id] = node;
        adj[node->id];   // make sure an entry exists even with no roads
    }

    // Roads work both ways
    void addEdge(int fromID, int toID, float distKM, int travelMin) {
        adj[fromID].emplace_back(fromID, toID, distKM, travelMin);
        adj[toID].emplace_back(toID, fromID, distKM, travelMin);
    }

    // Dijkstra's algorithm.
    // What: find the shortest path from a hospital to the nearest bank
    //       that has a usable bag (right type, not expired).
    // How:  1. Start at the source with distance 0 in a min-heap.
    //       2. Pop the closest unsettled node.
    //       3. If it is a bank with a usable bag (and not in 'skip') -> done.
    //       4. Otherwise relax its roads and repeat.
    // 'skip' holds banks we already used, so the next call finds the next
    // nearest one. Throws BloodNotFoundException if nothing is reachable.
    vector<Node*> dijkstra(int sourceID, const BloodType& wanted,
                           MatchMode mode = MatchMode::Exact,
                           const unordered_set<int>& skip = {}) {
        if (nodes.find(sourceID) == nodes.end())
            throw runtime_error("Unknown source node.");

        unordered_map<int, float> dist;   // best known distance
        unordered_map<int, int>   from;   // previous node on that path
        for (auto& p : nodes) {
            dist[p.first] = numeric_limits<float>::infinity();
            from[p.first] = -1;
        }
        dist[sourceID] = 0.0f;

        using Entry = pair<float, int>;   // (distance, nodeID)
        priority_queue<Entry, vector<Entry>, greater<Entry>> minHeap;
        minHeap.push({0.0f, sourceID});

        int targetID = -1;
        while (!minHeap.empty()) {
            auto [d, id] = minHeap.top();
            minHeap.pop();
            if (d > dist[id]) continue;   // outdated heap entry

            Node* cur = nodes.at(id);
            if (cur->getType() == "BloodBank" && skip.count(id) == 0) {
                BloodBank* bank = static_cast<BloodBank*>(cur);
                if (bank->hasUsable(wanted, mode)) { targetID = id; break; }
            }

            for (const Edge& e : adj.at(id)) {
                float nd = d + e.distanceKM;
                if (nd < dist[e.toID]) {
                    dist[e.toID] = nd;
                    from[e.toID] = id;
                    minHeap.push({nd, e.toID});
                }
            }
        }

        if (targetID == -1) throw BloodNotFoundException(wanted.label);

        // Walk backwards from the bank to the source, then flip
        vector<Node*> path;
        for (int at = targetID; at != -1; at = from[at]) path.push_back(nodes.at(at));
        reverse(path.begin(), path.end());
        return path;
    }

    // Find the road between two neighbouring nodes. Picks the shortest if
    // there are several.
    const Edge* findEdge(int a, int b) const {
        const Edge* best = nullptr;
        for (const Edge& e : adj.at(a))
            if (e.toID == b && (!best || e.distanceKM < best->distanceKM)) best = &e;
        return best;
    }

    int pathTravelTime(const vector<Node*>& path) const {
        int total = 0;
        for (size_t i = 0; i + 1 < path.size(); ++i)
            if (const Edge* e = findEdge(path[i]->id, path[i + 1]->id))
                total += e->travelTimeMin;
        return total;
    }

    float pathDistance(const vector<Node*>& path) const {
        float total = 0;
        for (size_t i = 0; i + 1 < path.size(); ++i)
            if (const Edge* e = findEdge(path[i]->id, path[i + 1]->id))
                total += e->distanceKM;
        return total;
    }

    void printPath(const vector<Node*>& path, const string& bloodType) const {
        cout << "\n==================================\n"
             << "  Route for blood type: " << bloodType << "\n"
             << "==================================\n";
        for (size_t i = 0; i < path.size(); ++i) {
            cout << "  " << (i + 1) << ". [" << path[i]->getType() << "]  "
                 << path[i]->name << "\n";
            if (i + 1 < path.size()) cout << "       |\n       v\n";
        }
        cout << "  Total distance : " << pathDistance(path) << " km\n"
             << "  Estimated time : " << pathTravelTime(path) << " min\n"
             << "==================================\n\n";
    }

    void printGraph() const {
        cout << "\nGraph adjacency list:\n";
        for (const auto& p : adj) {
            cout << "  [" << nodes.at(p.first)->getType() << "] "
                 << nodes.at(p.first)->name << " -> ";
            for (const Edge& e : p.second)
                cout << nodes.at(e.toID)->name << " (" << e.distanceKM
                     << "km/" << e.travelTimeMin << "min)  ";
            cout << "\n";
        }
    }
};
