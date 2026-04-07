# Multithreaded-bfs-Ranking

A C++ project that implements **multithreaded Breadth-First Search (BFS) ranking** on directed graphs loaded from edge-list files.

This project is the **next step toward a high-performance computing (HPC) BFS project**.  
The current version focuses on:

- loading large graph datasets from file
- running BFS from **all start nodes**
- distributing BFS jobs across multiple threads
- computing reachability for every node
- ranking nodes by how many nodes they can reach
- measuring graph build time and multithreaded BFS runtime

## Project goal

This repository extends the baseline single-threaded BFS implementation into a multithreaded version.

The current code uses a shared atomic work index so that multiple worker threads can safely and efficiently divide the set of BFS start nodes.

This version is intended to serve as a performance-oriented stepping stone before moving to more advanced graph-processing techniques such as:

- compact graph storage
- frontier-based BFS
- dense node remapping
- vector-based visited structures
- NUMA-aware graph traversal
- large-scale graph performance benchmarking

## Current features

- Loads a directed graph from an edge-list text file
- Skips metadata/comment lines that begin with `#`
- Stores the graph as an adjacency list using `unordered_map<int, vector<int>>`
- Ensures nodes that appear only as destinations are still included in the graph
- Builds a list of all possible BFS start nodes
- Uses multiple threads to process different start nodes in parallel
- Uses a shared `atomic<size_t>` counter to assign BFS work dynamically
- Runs BFS from every node in the graph
- Counts how many nodes are reachable from each start node
- Stores results in per-thread local vectors to reduce synchronization overhead
- Merges all thread-local results after processing finishes
- Sorts all nodes by reachable node count in descending order
- Prints the top 10 nodes with the highest reachability
- Measures:
  - graph build time
  - BFS ranking runtime
  - total runtime

## Input format

The program expects a graph file in edge-list format.

Example:

```bash
# Directed graph
# FromNodeId    ToNodeId
30 1412
30 3352
3 28
3 30
3 39
```

Each non-comment line represents a directed edge:

- src dst means src -> dst

## Build Instruction
Requirements:
  
 - C++17 or later
 - CMake 3.10 or later
 - GNU g++ / clang++ or another compatible compiler

## Build

From the project root:

```bash
mkdir -p build
cd build
cmake ..
make
```

## Run instructions

From the build/ directory:

```bash
./bfs /path/to/graph-file.txt [num_threads]
```
Example:

```bash
./bfs ~/MyProject/Multithreaded-bfs-Ranking/data/wiki-Vote.txt
./bfs ~/MyProject/Multithreaded-bfs-Ranking/data/soc-Slashdot0811.txt 8
./bfs ~/MyProject/Multithreaded-bfs-Ranking/data/soc-Slashdot0811.txt 48
```

## Example Output

```bash
Graph loaded successfully.
Number of nodes stored: 77360
Graph build time: 249 ms

Top 10 nodes with the most reachable nodes:
1. Node 0 -> 77360 reachable nodes
2. Node 1 -> 77360 reachable nodes
3. Node 2 -> 77360 reachable nodes
4. Node 3 -> 77360 reachable nodes
5. Node 4 -> 77360 reachable nodes
6. Node 5 -> 77360 reachable nodes
7. Node 6 -> 77360 reachable nodes
8. Node 7 -> 77360 reachable nodes
9. Node 8 -> 77360 reachable nodes
10. Node 9 -> 77360 reachable nodes

BFS ranking runtime: 48423 ms
Total runtime (graph build + all BFS): 48688 ms
```

## What this result means

For each node in the graph, the program runs BFS and counts how many nodes are reachable by following directed edges.

A result like:

```bash
Node 4 -> 2317 reachable nodes
```
means:

 - starting from node 4
 - BFS can reach 2317 nodes total
 - this count includes the start node itself

Because the graph is directed, this does not imply the reverse is true.

If node A can reach node B, node B may or may not be able to reach node A.

## How the multithreading works

The program first builds a vector containing all node IDs in the graph.

Each worker thread repeatedly:
 - claims the next available start-node index using an atomic counter
 - runs BFS from that start node
 - stores the result in its own local result vector

This design helps reduce synchronization overhead because:
 - the graph is shared as read-only
 - work assignment uses a lightweight atomic counter
 - result storage is thread-local during processing
 - merging happens only once after all threads finish

## Performance summary
On the soc-Slashdot0811.txt dataset, the program showed strong scaling as thread count increased.

Example observed runtimes:
 - 4 threads: 399791 ms
 - 8 threads: 205875 ms
 - 16 threads: 106639 ms
 - 32 threads: 60986 ms
 - 48 threads: 48423 ms
 - 64 threads: 48826 ms
 - 96 threads: 51542 ms

These results suggest:
 - strong speedup from 4 to 32 threads
 - continued improvement up to 48 threads
 - little benefit beyond 48 threads for this workload
 - likely saturation from memory bandwidth and data-structure overhead at higher thread counts



## Notes

Running BFS from every node is still computationally expensive, even with multithreading.

For large graphs, runtime can remain substantial because each BFS performs many memory accesses and the current implementation uses hash-based containers.

This is expected and is part of the motivation for future optimization work.
 


## Repository structure

```bash
Multithreaded-bfs-Ranking/
├── CMakeLists.txt
├── README.md
├── data/
├── include/
└── src/
    └── main.cpp
```
