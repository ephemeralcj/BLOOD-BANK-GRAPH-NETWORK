#pragma once
#include <queue>
#include <string>
#include <iostream>
#include <stdexcept>
using namespace std;

// BloodRequest: one hospital's pending request.
// Higher urgency goes first; equal urgency goes first-come-first-served.
struct BloodRequest {
    int    hospitalID = 0;
    string hospitalName;
    string bloodType;
    int    amountML = 450;
    int    urgency = 1;        // 1 (routine) to 3 (critical)
    bool   allowSub = true;    // may compatible types be used?
    int    order = 0;          // arrival number, breaks urgency ties

    BloodRequest() = default;
    BloodRequest(int id, const string& name, const string& type,
                 int ml, int urg, bool sub)
        : hospitalID(id), hospitalName(name), bloodType(type),
          amountML(ml), urgency(urg), allowSub(sub), order(nextOrder()) {}

    // priority_queue is a max-heap: "less" means lower priority
    bool operator<(const BloodRequest& o) const {
        if (urgency != o.urgency) return urgency < o.urgency;
        return order > o.order;   // older request wins a tie
    }

private:
    static int nextOrder() { static int counter = 0; return ++counter; }
};

// RequestScheduler: a priority queue that works for any request type T.
// Template, so it could also schedule supply requests, etc.
template <typename T>
class RequestScheduler {
private:
    priority_queue<T> heap;

public:
    void enqueue(const T& request) {
        heap.push(request);
        cout << "[QUEUE] Request added - urgency " << request.urgency << "\n";
    }

    // Remove and return the most urgent request
    T dequeue() {
        if (heap.empty()) throw runtime_error("No pending requests.");
        T top = heap.top();
        heap.pop();
        return top;
    }

    bool isEmpty() const { return heap.empty(); }
    int  size()    const { return static_cast<int>(heap.size()); }

    // A priority_queue can't be looped over, so print from a copy
    void printQueue() const {
        auto temp = heap;
        cout << "\nPending requests (" << heap.size() << "):\n";
        while (!temp.empty()) {
            const T& r = temp.top();
            cout << "  Urgency " << r.urgency << "  |  " << r.hospitalName
                 << "  |  " << r.bloodType << "  |  " << r.amountML << " ml\n";
            temp.pop();
        }
    }
};
