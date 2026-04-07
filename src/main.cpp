#include <atomic>         
#include <chrono>          
#include <fstream>         
#include <iostream>       
#include <queue>           
#include <sstream>        
#include <string>          
#include <thread>         
#include <unordered_map>   
#include <unordered_set>   
#include <utility>         
#include <vector>          
#include <algorithm>       

using namespace std;

// Graph type:
// key   = node ID
// value = vector of outgoing neighbors
using Graph = unordered_map<int, vector<int>>;

// Load a directed graph from an edge-list text file.
Graph loadGraphFromEdgeList(const string& filename) {
    // Open the input file
    ifstream loadFile(filename);

    // If file cannot be opened, print error and stop the program
    if (!loadFile.is_open()) {
        cerr << "Error: Could not open file: " << filename << endl;
        exit(1);
    }

    Graph graph;


    string line;
    int src, dst;

    // Read the file one line at a time
    while (getline(loadFile, line)) {
        // Skip empty lines or comment lines starting with '#'
        if (line.empty() || line[0] == '#') {
            continue;
        }

        istringstream iss(line);
        if (!(iss >> src >> dst)) {
            continue;
        }

        // Add a directed edge: src -> dst
        graph[src].push_back(dst);

        // Make sure dst also exists as a node in the graph,
        // even if it has no outgoing edges.
        if (graph.find(dst) == graph.end()) {
            graph[dst] = {};
        }
    }

    // Return the fully built graph
    return graph;
}

// Run BFS from one starting node and return how many nodes are reachable.
// This function is single-threaded internally.
// Each thread will call this function for different start nodes.
int countReachableNodes(const Graph& graph, int startNode) {
    // Try to find the start node in the graph
    auto it = graph.find(startNode);

    // If the start node does not exist, nothing is reachable
    if (it == graph.end()) {
        return 0;
    }

    // visited keeps track of which nodes we have already seen
    unordered_set<int> visited;

    // q is the standard BFS queue
    queue<int> q;

    // Mark the starting node as visited
    visited.insert(startNode);

    // Push the starting node into the BFS queue
    q.push(startNode);

    // Count how many nodes BFS reaches
    int visitedCount = 0;

    // Continue until there are no more nodes to explore
    while (!q.empty()) {
        // Take the node at the front of the queue
        int currentNodeID = q.front();
        q.pop();

        // We are now visiting this node
        visitedCount++;
        auto currentNode = graph.find(currentNodeID);

        // If it exists, examine all of its outgoing neighbors
        if (currentNode != graph.end()) {
            for (int neighbor : currentNode->second) {
                // If this neighbor has not been visited yet
                if (visited.find(neighbor) == visited.end()) {
                    // Mark it visited
                    visited.insert(neighbor);
                    // Add it to the queue for future processing
                    q.push(neighbor);
                }
            }
        }
    }

    // Return how many nodes were reachable from startNode
    return visitedCount;
}

// Worker thread function.
// Each thread repeatedly grabs the next available start node index,
// runs BFS from that node, and stores the result in its own local vector.
void workerFunction(
    const Graph& graph,                    // Shared read-only graph
    const vector<int>& startNodes,         // Shared list of all possible start nodes
    atomic<size_t>& nextIndex,             // Shared atomic work counter
    vector<pair<int, int>>& localResults   // private result vector
) {

    while (true) {
        // Atomically take the current value of nextIndex and then increment it by 1.
        // Each thread gets a unique index.
        size_t index = nextIndex.fetch_add(1, memory_order_relaxed);

        // If the claimed index is outside the valid range,
        // then there is no more work left for this thread.
        if (index >= startNodes.size()) {
            break;
        }

        // Get the actual start node ID from the startNodes vector
        int startNode = startNodes[index];

        // Run BFS from this start node and count reachable nodes
        int reachableCount = countReachableNodes(graph, startNode);

        // Store the result locally:
        // first  = node ID
        // second = reachable node count
        localResults.push_back({startNode, reachableCount});
    }
}

int main(int argc, char* argv[]) {
    // Command-line usage:
    // argv[1] = input file path
    // argv[2] = optional number of threads

    // Validate number of command-line arguments
    if (argc < 2 || argc > 3) {
        cerr << "Usage: " << argv[0] << " <path_to_file> [num_threads]" << endl;
        return 1;
    }

    // Save the input filename
    string filename = argv[1];

    
    int numThreads;
    if (numThreads <= 0) {
        numThreads = 1;
    }
    if (argc == 3) {
        numThreads = stoi(argv[2]);
        // Reject invalid thread counts
        if (numThreads <= 0) {
            cerr << "Error: num_threads must be > 0" << endl;
            return 1;
        }
    }

    // Start measuring total program runtime
    auto total_start_time = chrono::high_resolution_clock::now();

    // Start measuring graph building time
    auto graph_build_start = chrono::high_resolution_clock::now();

    // Load the graph from file
    Graph graph = loadGraphFromEdgeList(filename);

    // Stop measuring graph building time
    auto graph_build_end = chrono::high_resolution_clock::now();

    // Convert graph build duration to milliseconds
    auto graph_build_duration =
        chrono::duration_cast<chrono::milliseconds>(
            graph_build_end - graph_build_start);

    // Print graph loading information
    cout << "Graph loaded successfully.\n";
    cout << "Number of nodes stored: " << graph.size() << '\n';
    cout << "Graph build time: " << graph_build_duration.count() << " ms\n";

    // Build a vector containing every node ID in the graph.
    vector<int> startNodes;

    // Reserve memory in advance to avoid repeated reallocations
    startNodes.reserve(graph.size());

    // Copy all node IDs from the graph into startNodes
    for (const auto& entry : graph) {
        startNodes.push_back(entry.first);
    }

    // Shared atomic counter used by all threads to claim work
    atomic<size_t> nextIndex{0};

    // Each thread stores its results in its own local vector
    vector<vector<pair<int, int>>> threadResults(numThreads);

    // Container to hold the actual thread objects
    vector<thread> workers;

   
    auto bfs_start_time = chrono::high_resolution_clock::now();

    // Launch worker threads
    for (int i = 0; i < numThreads; i++) {
        workers.emplace_back(
            workerFunction,        // Function each thread will run
            cref(graph),           // Pass graph by const reference
            cref(startNodes),      // Pass startNodes by const reference
            ref(nextIndex),        // Pass shared atomic index by reference
            ref(threadResults[i])  // Pass this thread's own result vector by reference
        );
    }

    for (auto& t : workers) {
        if (t.joinable()) {
            t.join();
        }
    }


    auto bfs_end_time = chrono::high_resolution_clock::now();

    // Convert BFS phase duration to milliseconds
    auto bfs_duration =
        chrono::duration_cast<chrono::milliseconds>(
            bfs_end_time - bfs_start_time);

    // Merge all thread-local result vectors into one final ranking vector
    vector<pair<int, int>> ranking;


    // Copy each thread's local results into the final ranking vector
    for (auto& localVec : threadResults) {
        for (auto& result : localVec) {
            ranking.push_back(result);
        }
    }
    // Sort results in descending order by reachable count.
    // If two nodes have the same reachable count,
    // then sort by smaller node ID first.
    sort(ranking.begin(), ranking.end(),
         [](const pair<int, int>& a, const pair<int, int>& b) {
             if (a.second != b.second) {
                 return a.second > b.second;
             }
             return a.first < b.first;
         });

    // Print top 10 results
    cout << "\nTop 10 nodes with the most reachable nodes:\n";

    // If graph has fewer than 10 nodes, print only what's available
    int topK = min(10, static_cast<int>(ranking.size()));

    // Print the first topK entries
    for (int i = 0; i < topK; i++) {
        cout << i + 1 << ". Node " << ranking[i].first
             << " -> " << ranking[i].second << " reachable nodes\n";
    }

    // Stop total program timing
    auto total_end_time = chrono::high_resolution_clock::now();

    // Convert total runtime to milliseconds
    auto total_duration =
        chrono::duration_cast<chrono::milliseconds>(
            total_end_time - total_start_time);

    // Print timing summary
    cout << "\nBFS ranking runtime: " << bfs_duration.count() << " ms\n";
    cout << "Total runtime (graph build + all BFS): "
         << total_duration.count() << " ms\n";

    // Normal successful exit
    return 0;
}