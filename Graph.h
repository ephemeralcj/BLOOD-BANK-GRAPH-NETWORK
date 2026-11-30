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

class BloodNotFoundException : public exception {
    string msg;
public:
    explicit BloodNotFoundException(const string& type)
        : msg("No reachable blood bank has usable blood of type: " + type) {}
    const char* what() const noexcept override { return msg.c_str(); }
};

struct Edge {
    int   fromID, toID;
    float distanceKM;
    int   travelTimeMin;

    Edge(int f, int t, float d, int tt)
        : fromID(f), toID(t), distanceKM(d), travelTimeMin(tt) {}
};

class Graph {
public:
    unordered_map<int, Node*> nodes;
    unordered_map<int, vector<Edge>> adj;

    Graph() = default;
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    ~Graph() {
        for (auto& p : nodes) delete p.second;
    }

    void addNode(Node* node) {
        nodes[node->id] = node;
        adj[node->id];
    }

    void addEdge(int a, int b, float km, int minutes) {
        adj[a].emplace_back(a, b, km, minutes);
        adj[b].emplace_back(b, a, km, minutes);
    }

    // Nearest bank that has something usable. Banks in 'skip' are ignored,
    // which is how dispatch() asks for the next closest one.
    vector<Node*> dijkstra(int sourceID, const BloodType& wanted,
                           MatchMode mode = MatchMode::Exact,
                           const unordered_set<int>& skip = {}) {
        if (nodes.find(sourceID) == nodes.end())
            throw runtime_error("Unknown source node.");

        unordered_map<int, float> dist;
        unordered_map<int, int>   from;
        for (auto& p : nodes) {
            dist[p.first] = numeric_limits<float>::infinity();
            from[p.first] = -1;
        }
        dist[sourceID] = 0.0f;

        using Entry = pair<float, int>;
        priority_queue<Entry, vector<Entry>, greater<Entry>> minHeap;
        minHeap.push({0.0f, sourceID});

        int target = -1;
        while (!minHeap.empty()) {
            auto [d, id] = minHeap.top();
            minHeap.pop();
            if (d > dist[id]) continue;

            Node* cur = nodes.at(id);
            if (cur->getType() == "BloodBank" && skip.count(id) == 0) {
                BloodBank* bank = static_cast<BloodBank*>(cur);
                if (bank->hasUsable(wanted, mode)) {
                    target = id;
                    break;
                }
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

        if (target == -1) throw BloodNotFoundException(wanted.label);

        vector<Node*> path;
        for (int at = target; at != -1; at = from[at]) path.push_back(nodes.at(at));
        reverse(path.begin(), path.end());
        return path;
    }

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
