#pragma once
#include "Graph.h"
#include "EventRecorder.h"
#include "Dijkstra.h"
#include "BellmanFord.h"
#include "Kruskal.h"
#include "Prim.h"
#include "TopologicalSort.h"
#include "Bipartite.h"
#include "CriticalPoints.h"
#include "EdmondsKarp.h"
#include <vector>
#include <string>
#include <sstream>

// Executes the algorithm associated with each campaign mission and records
// the actual algorithm events for the F6 step viewer.
class AlgorithmRunner {
public:
    bool run(const Graph& g, int mission, EventRecorder& events, std::string& summary) const {
        events.clear();
        const int n = g.getVertexCount();
        if (n <= 0) { summary = "No graph loaded."; return false; }
        std::vector<int> a(n, -1), b(n, -1);
        std::vector<Edge> resultEdges(n + g.getEdgeCount() + 4);
        int count = 0, total = 0;
        bool ok = false;
        std::ostringstream out;
        switch (mission) {
        case 1: {
            out << "MAP REPORT | vertices=" << n << ", edges=" << g.getEdgeCount() << "\nAdjacency list: ";
            for (int i = 0; i < n; ++i) {
                const Vertex* v = g.getVertexAt(i);
                if (!v) continue;
                out << v->id << "(" << v->name << "):[";
                const EdgeNode* e = g.getAdjacencyHead(i);
                bool first = true;
                while (e) {
                    if (!first) out << ", ";
                    out << e->destinationIndex;
                    first = false;
                    e = e->next;
                }
                out << "] ";
            }
            out << "| Degree by vertex: ";
            for (int i = 0; i < n; ++i) {
                const Vertex* v = g.getVertexAt(i);
                if (v) out << v->id << "=" << g.getDegree(v->id) << " ";
            }
            out << "| Adjacency matrix (rows/columns follow vertex order): ";
            for (int i = 0; i < n; ++i) {
                for (int j = 0; j < n; ++j) {
                    bool adjacent = false;
                    const EdgeNode* e = g.getAdjacencyHead(i);
                    while (e) { if (e->destinationIndex == j) adjacent = true; e = e->next; }
                    out << (adjacent ? 1 : 0) << (j + 1 == n ? "; " : " ");
                }
            }
            out << "| Edge list: ";
            for (int i = 0; i < g.getEdgeCount(); ++i) {
                const Edge* e = g.getEdgeAt(i);
                if (e) out << e->fromID << (e->directed ? "->" : "--") << e->toID << "(w=" << e->weight << ") ";
            }
            ok = true;
            break;
        }
        case 2:
            out << "BFS then DFS executed from the Vault. F6 steps through recorded events. ";
            g.BFS(0, &events);
            g.DFS(0, &events);
            ok = events.getEventCount() > 0;
            break;
        case 3: {
            Dijkstra alg; ok = alg.findShortestPaths(g, 0, a.data(), b.data(), &events);
            out << "Dijkstra distances: "; for (int i = 0; i < n; ++i) out << i << "=" << a[i] << " "; break;
        }
        case 4: {
            BellmanFord alg; ok = alg.findShortestPaths(g, 0, a.data(), b.data(), &events);
            out << (ok ? "Bellman-Ford distances: " : "Bellman-Ford detected a reachable negative cycle. ");
            for (int i = 0; i < n; ++i) out << i << "=" << a[i] << " "; break;
        }
        case 5: { Kruskal alg; ok = alg.findMST(g, resultEdges.data(), count, total, &events); out << "Kruskal MST edges=" << count << ", total weight=" << total; break; }
        case 6: { Prim alg; ok = alg.findMST(g, 0, resultEdges.data(), count, total, &events); out << "Prim MST edges=" << count << ", total weight=" << total; break; }
        case 7: { TopologicalSort alg; ok = alg.kahnSort(g, a.data(), count, &events); out << (ok ? "Topological order: " : "Directed cycle: no topological order. "); for (int i = 0; i < count; ++i) out << a[i] << " "; break; }
        case 8: { Bipartite alg; ok = alg.checkBipartite(g, a.data(), &events); out << (ok ? "Graph is bipartite. " : "Graph is not bipartite. "); if (ok) for (int i = 0; i < n; ++i) out << i << ":" << a[i] << " "; break; }
        case 9: { CriticalPoints alg; int bridges = 0, arts = 0; std::vector<int> art(n); ok = alg.findCriticalPoints(g, resultEdges.data(), bridges, art.data(), arts, &events); out << "Critical-point analysis: bridges=" << bridges << ", articulation points=" << arts; break; }
        case 10: { EdmondsKarp alg; int flow = 0, cuts = 0; std::vector<int> flows(g.getEdgeCount()); ok = alg.findMaxFlow(g, 0, n - 1, flow, resultEdges.data(), cuts, flows.data(), &events); out << "Maximum flow=" << flow << ", min-cut edges=" << cuts; break; }
        default: summary = "Unknown mission."; return false;
        }
        summary = out.str();
        return ok;
    }
};
