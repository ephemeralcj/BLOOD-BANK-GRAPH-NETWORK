# BLOOD-BANK-GRAPH-NETWORK
A C++17 console program that models a city's hospitals and blood banks as a weighted graph. When a hospital asks for blood, the program finds the nearest bank that has a usable bag of the right type, takes bags until the request is covered, and logs the route.

# Blood Bank Graph Network

A C++17 console application that models a city's hospital and blood-bank
network as a weighted graph, and dispatches blood from the nearest usable
supply using Dijkstra's algorithm.

When a hospital requests blood, the program finds the closest bank that
has a compatible, non-expired bag, takes bags until the request is
covered, and logs the route. Requests can also be queued by urgency.

---

## Features

- **Graph model** — hospitals and blood banks are nodes; roads are
  bidirectional weighted edges (distance in km, time in minutes).
- **Nearest-bank search** — Dijkstra's algorithm with a min-heap finds
  the closest bank with a usable bag. If that bank runs out, it is added
  to a skip list and the search repeats for the next nearest one.
- **Blood-type compatibility** — exact-type matching first, then
  compatible substitute types (using antigen rules: O− is the universal
  donor, AB+ the universal recipient).
- **Whole-bag dispensing** — bags are taken least-universal first (to
  spare O−) and soonest-to-expire first.
- **Priority request queue** — higher-urgency requests are served first;
  ties break first-come-first-served.
- **Dispatch log** — every delivery is appended to `dispatch_log.txt`
  with the hospital, bags used, route, distance and ETA.
- **Expiry cleanup** — expired bags can be removed from all banks.

---

## Files

| File | Purpose |
|------|---------|
| `main.cpp` | Menu, sample network, dispatch logic, logging |
| `Graph.h` | Graph class, edges, Dijkstra, path utilities |
| `Node.h` | `Node` base class, `Hospital`, `BloodBank` |
| `BloodUnit.h` | `BloodType` rules and the `BloodUnit` bag class |
| `Scheduler.h` | `BloodRequest` and the priority-queue scheduler |

---

## Build & Run

Requires a C++17 compiler (g++ 7+ or MSVC 2017+).

```bash
g++ -std=c++17 main.cpp -o bloodbank
./bloodbank
```

On Windows (with MinGW/WSL), run `bloodbank.exe` or `./bloodbank`
respectively.

---

## Sample Network

Three hospitals and three blood banks in the Addis Ababa area, connected
by weighted roads:

- **Hospitals:** St. Paul's (urgency 3), Tikur Anbessa (2), MCM General (1)
- **Banks:** Central, Lideta, Ethiopian Red Cross (Stadium)

Dispatching **1000 ml of O+** to St. Paul's produces three legs:

```
Leg A: Central Blood Bank                3.2 km, 12 min, 450 ml
Leg B: Lideta Blood Center               5.8 km, 22 min, 450 ml
Leg C: Ethiopian Red Cross (Stadium)     8.3 km, 31 min, 450 ml
Request complete: 1350 ml delivered.
```

(Three whole bags = 1350 ml, slightly over the 1000 ml request — bags
are never split.)

---

## Menu Options

```
1. Dispatch blood now
2. View all blood bank stock
3. View graph (adjacency list)
4. View pending request queue
5. Process next queued request
6. View dispatch log
7. Add a request to the queue
8. Remove expired blood bags
0. Exit
```

---

## How Dijkstra Is Used

1. Start at the requesting hospital with distance 0 in a min-heap.
2. Pop the closest unsettled node.
3. If it is a bank, not in the skip list, and has a usable bag of the
   wanted type → stop (first match is the nearest).
4. Otherwise relax its outgoing roads and repeat.
5. Rebuild the route by walking the `from` map backwards, then reverse.

If no reachable bank matches, `BloodNotFoundException` is thrown and the
caller falls back to compatible substitute types.

---

## Notes

- The graph owns raw `Node*` pointers and `BloodBank` owns its
  `BloodUnit*` bags; copying is disabled to prevent double-deletes.
- Routes are chosen by **distance**; travel time is summed afterwards
  along the chosen path.
