# DSA Summative Project

**Student:** Deng Mayen Deng Akol  
**Course:** Data Structures and Algorithms  
**Institution:** African Leadership University  
**Due:** Monday 23 June 2026, 11:59 PM  

---

## Project Structure

```
summative/
├── q1_incident_tracker/        # Q1 – Emergency Dispatch (Doubly Linked List)
├── q2_procedure_validator/     # Q2 – Maintenance Validator (BST)
├── q3_route_analyzer/          # Q3 – Airline Routes (Directed Graph)
├── q4_robot_navigation/        # Q4 – Campus Robot (Dijkstra)
└── q5_huffman/                 # Q5 – Telemetry Compression (Huffman)
```

---

## Compilation & Execution

Each question has its own `Makefile`. From the project root:

```bash
# Q1
cd q1_incident_tracker && make && ./incident_tracker

# Q2
cd q2_procedure_validator && make && ./procedure_validator

# Q3
cd q3_route_analyzer && make && ./route_analyzer

# Q4
cd q4_robot_navigation && make && ./robot_navigation

# Q5
cd q5_huffman && make && ./huffman_compress
```

> **Requirements:** GCC, POSIX pthreads (standard on Linux/macOS).

---

## Question Summaries

### Q1 – Emergency Dispatch Incident Tracker
- **Data Structure:** Doubly linked list (circular buffer, max 25 nodes)
- Supports bidirectional navigation (`f`/`b`), live incident monitoring via POSIX thread, capacity-enforced auto-eviction of oldest incident, full session save to `session.log`.

### Q2 – Secure Maintenance Procedure Validator
- **Data Structure:** Binary Search Tree (BST)
- Loads up to 50 approved procedures from `procedures.txt`. Exact match → approve; Levenshtein edit-distance ≤ 3 → suggest closest; otherwise → reject and log to `audit.log`.

### Q3 – Airline Route Relationship Analyzer
- **Data Structure:** Directed graph (adjacency list + matrix)
- Dynamic add/remove airports and routes. Queries show outgoing and incoming connections. Full adjacency matrix display.

### Q4 – Campus Delivery Robot Navigation
- **Data Structure:** Undirected weighted graph (adjacency matrix)
- Dijkstra's algorithm computes shortest path from any building to Dormitory. Displays path and total distance. Handles invalid building names gracefully.

### Q5 – Telemetry Data Compression Utility
- **Algorithm:** Huffman coding
- Min-heap priority queue builds optimal prefix-free codes. Bit-level I/O compresses to `telemetry.huff`. Decompresses to `telemetry_restored.txt`. Byte-level verification confirms lossless restoration.

---

## References

- Cormen, T. H., Leiserson, C. E., Rivest, R. L., & Stein, C. (2022). *Introduction to algorithms* (4th ed.). MIT Press.
- Sedgewick, R., & Wayne, K. (2011). *Algorithms* (4th ed.). Addison-Wesley.
- Knuth, D. E. (1997). *The art of computer programming, Vol. 3: Sorting and searching* (2nd ed.). Addison-Wesley.
- Huffman, D. A. (1952). A method for the construction of minimum-redundancy codes. *Proceedings of the IRE, 40*(9), 1098–1101. https://doi.org/10.1109/JRPROC.1952.273898
- Dijkstra, E. W. (1959). A note on two problems in connexion with graphs. *Numerische Mathematik, 1*(1), 269–271.