// Graph.cpp
#include "Graph.h"
#include <algorithm>
#include <sstream>
#include <stdexcept>

Graph::Graph(int vertexCount) : adj_(vertexCount) {}

void Graph::addEdge(int u, int v) {
    if (u == v) return;                       // no self loops
    if (u < 0 || v < 0 || u >= size() || v >= size())
        throw std::out_of_range("Graph::addEdge: vertex out of range");
    adj_[u].insert(v);
    adj_[v].insert(u);
}

bool Graph::hasEdge(int u, int v) const {
    return adj_[u].count(v) > 0;
}

int Graph::edgeCount() const {
    int total = 0;
    for (const auto& s : adj_) total += static_cast<int>(s.size());
    return total / 2;
}

std::vector<int> Graph::greedyColoring(const std::vector<int>& order,
                                       const std::vector<std::string>* names,
                                       std::vector<std::string>* trace) const {
    const int n = size();
    std::vector<int> color(n, -1);
    auto nameOf = [&](int v) {
        return (names && v < static_cast<int>(names->size())) ? (*names)[v] : std::to_string(v);
    };

    for (int v : order) {
        // 1. Mark the colours that the already-coloured neighbours use.
        std::vector<bool> used(n + 1, false);
        std::set<int> usedList;
        for (int u : adj_[v]) {
            if (color[u] >= 0) {
                used[color[u]] = true;
                usedList.insert(color[u]);
            }
        }
        // 2. Pick the smallest colour that is free.
        int c = 0;
        while (used[c]) ++c;
        color[v] = c;

        if (trace) {
            std::ostringstream line;
            line << nameOf(v) << ": ";
            if (usedList.empty()) {
                line << "no coloured neighbour -> Slot " << c + 1;
            } else {
                line << "neighbours already use slot(s) {";
                bool first = true;
                for (int x : usedList) { line << (first ? "" : ", ") << x + 1; first = false; }
                line << "} -> smallest free is Slot " << c + 1;
            }
            trace->push_back(line.str());
        }
    }
    return color;
}

std::vector<int> Graph::dsaturColoring(std::vector<int>* visitOrder) const {
    const int n = size();
    std::vector<int> color(n, -1);
    std::vector<std::set<int>> neighbourColors(n);   // saturation = size of this set

    for (int step = 0; step < n; ++step) {
        // Choose uncoloured vertex with max saturation, ties broken by degree, then index.
        int best = -1;
        for (int v = 0; v < n; ++v) {
            if (color[v] != -1) continue;
            if (best == -1) { best = v; continue; }
            int sv = static_cast<int>(neighbourColors[v].size());
            int sb = static_cast<int>(neighbourColors[best].size());
            if (sv > sb || (sv == sb && degree(v) > degree(best))) best = v;
        }
        int c = 0;
        while (neighbourColors[best].count(c)) ++c;
        color[best] = c;
        if (visitOrder) visitOrder->push_back(best);
        for (int u : adj_[best]) neighbourColors[u].insert(c);
    }
    return color;
}

bool Graph::isValidColoring(const std::vector<int>& colors) const {
    if (static_cast<int>(colors.size()) != size()) return false;
    for (int v = 0; v < size(); ++v) {
        if (colors[v] < 0) return false;
        for (int u : adj_[v])
            if (colors[u] == colors[v]) return false;
    }
    return true;
}

int Graph::countColors(const std::vector<int>& colors) {
    int mx = -1;
    for (int c : colors) mx = std::max(mx, c);
    return mx + 1;
}

// ---------------------------------------------------------------------------
// Bron-Kerbosch with pivoting.  R = current clique, P = candidates, X = excluded.
static void bronKerbosch(const std::vector<std::set<int>>& adj, std::vector<int>& R,
                         std::vector<int> P, std::vector<int> X,
                         std::vector<int>& best, long long& steps, long long limit) {
    if (++steps > limit) return;
    if (P.empty() && X.empty()) {
        if (R.size() > best.size()) best = R;
        return;
    }
    if (R.size() + P.size() <= best.size()) return;   // cannot beat the best

    int pivot = P.empty() ? X[0] : P[0];
    for (int v : P) if (adj[v].size() > adj[pivot].size()) pivot = v;
    for (int v : X) if (adj[v].size() > adj[pivot].size()) pivot = v;

    std::vector<int> candidates;
    for (int v : P) if (!adj[pivot].count(v)) candidates.push_back(v);

    for (int v : candidates) {
        std::vector<int> P2, X2;
        for (int u : P) if (adj[v].count(u)) P2.push_back(u);
        for (int u : X) if (adj[v].count(u)) X2.push_back(u);
        R.push_back(v);
        bronKerbosch(adj, R, P2, X2, best, steps, limit);
        R.pop_back();
        P.erase(std::find(P.begin(), P.end(), v));
        X.push_back(v);
    }
}

std::vector<int> Graph::largestClique(long long stepLimit) const {
    std::vector<int> R, P, X, best;
    for (int v = 0; v < size(); ++v) P.push_back(v);
    long long steps = 0;
    bronKerbosch(adj_, R, P, X, best, steps, stepLimit);
    std::sort(best.begin(), best.end());
    return best;
}
