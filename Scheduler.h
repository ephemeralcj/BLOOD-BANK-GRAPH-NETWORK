#pragma once
#include <queue>
#include <string>
#include <iostream>
#include <stdexcept>
using namespace std;

struct BloodRequest {
    int    hospitalID = 0;
    string hospitalName;
    string bloodType;
    int    amountML = 450;
    int    urgency = 1;
    bool   allowSub = true;
    int    order = 0;

    BloodRequest() = default;
    BloodRequest(int id, const string& name, const string& type,
                 int ml, int urg, bool sub)
        : hospitalID(id), hospitalName(name), bloodType(type),
          amountML(ml), urgency(urg), allowSub(sub), order(nextOrder()) {}

    // priority_queue pops the "largest", so higher urgency wins and
    // for equal urgency the earlier request does
    bool operator<(const BloodRequest& o) const {
        if (urgency != o.urgency) return urgency < o.urgency;
        return order > o.order;
    }

private:
    static int nextOrder() {
        static int counter = 0;
        return ++counter;
    }
};

template <typename T>
class RequestScheduler {
    priority_queue<T> heap;

public:
    void enqueue(const T& request) {
        heap.push(request);
        cout << "[QUEUE] Request added - urgency " << request.urgency << "\n";
    }

    T dequeue() {
        if (heap.empty()) throw runtime_error("No pending requests.");
        T top = heap.top();
        heap.pop();
        return top;
    }

    bool isEmpty() const { return heap.empty(); }
    int  size() const { return static_cast<int>(heap.size()); }

    void printQueue() const {
        auto copy = heap;
        cout << "\nPending requests (" << heap.size() << "):\n";
        while (!copy.empty()) {
            const T& r = copy.top();
            cout << "  Urgency " << r.urgency << "  |  " << r.hospitalName
                 << "  |  " << r.bloodType << "  |  " << r.amountML << " ml\n";
            copy.pop();
        }
    }
};
