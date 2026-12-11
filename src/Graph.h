// Graph.h - undirected graph + greedy graph colouring.
// Vertices are numbered 0..n-1. In this project vertex i = exam i, and an
// edge u-v means "exams u and v share at least one student".
// A colour is a time slot: colours 0,1,2,... = slots 1,2,3,...
#pragma once

#include <set>
#include <string>
#include <vector>

class Graph {
public:
    explicit Graph(int vertexCount = 0);

    int size() const { return static_cast<int>(adj_.size()); }
    void addEdge(int u, int v);
    bool hasEdge(int u, int v) const;
    int degree(int v) const { return static_cast<int>(adj_[v].size()); }
    const std::set<int>& neighbors(int v) const { return adj_[v]; }
    int edgeCount() const;

    // Greedy colouring: visit vertices in the given order and give each one the
    // smallest colour not already used by a coloured neighbour.
    // If 'trace' is not null, a human readable line is added for every step.
    std::vector<int> greedyColoring(const std::vector<int>& order,
                                    const std::vector<std::string>* names = nullptr,
                                    std::vector<std::string>* trace = nullptr) const;

    // DSatur: a greedy variant that always picks the uncoloured vertex whose
    // neighbours already use the most different colours (ties: highest degree).
    std::vector<int> dsaturColoring(std::vector<int>* visitOrder = nullptr) const;

    bool isValidColoring(const std::vector<int>& colors) const;

    // Largest group of vertices that are all connected to each other (a clique).
    // A clique of size k needs k different colours, so k is a lower bound on the
    // number of time slots. Uses Bron-Kerbosch with a step limit for big graphs.
    std::vector<int> largestClique(long long stepLimit = 200000) const;
    static int countColors(const std::vector<int>& colors);

private:
    std::vector<std::set<int>> adj_;   // adjacency list (set = no duplicate edges)
};
