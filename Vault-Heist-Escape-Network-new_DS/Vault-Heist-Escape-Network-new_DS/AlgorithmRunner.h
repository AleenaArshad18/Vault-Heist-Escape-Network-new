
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
#include <string>

class AlgorithmRunner {
public:
    bool run(const Graph& g, int mission, EventRecorder& events, std::string& summary) const {

        events.clear();

        const int n = g.getVertexCount();

        if (n <= 0) {
            summary = "No graph loaded.";
            return false;
        }

        // Dynamic arrays instead of vector
        int* a = new int[n];
        int* b = new int[n];

        int edgeCount = g.getEdgeCount();

        Edge* resultEdges = new Edge[n + edgeCount + 4];

        int count = 0;
        int total = 0;
        bool ok = false;

        // Initialize arrays
        for (int i = 0; i < n; i++) {
            a[i] = -1;
            b[i] = -1;
        }

        std::string out;

        switch (mission) {

        case 1: {

            out += "MAP REPORT | vertices=";
            out += std::to_string(n);
            out += ", edges=";
            out += std::to_string(edgeCount);
            out += "\nAdjacency list: ";

            for (int i = 0; i < n; i++) {

                const Vertex* v = g.getVertexAt(i);

                if (!v)
                    continue;

                out += std::to_string(v->id);
                out += "(";
                out += v->name;
                out += "):[";

                const EdgeNode* e = g.getAdjacencyHead(i);

                bool first = true;

                while (e) {

                    if (!first)
                        out += ", ";

                    out += std::to_string(e->destinationIndex);

                    first = false;
                    e = e->next;
                }

                out += "] ";
            }

            out += "| Degree by vertex: ";

            for (int i = 0; i < n; i++) {

                const Vertex* v = g.getVertexAt(i);

                if (v) {
                    out += std::to_string(v->id);
                    out += "=";
                    out += std::to_string(g.getDegree(v->id));
                    out += " ";
                }
            }

            out += "| Adjacency matrix (rows/columns follow vertex order): ";

            for (int i = 0; i < n; i++) {

                for (int j = 0; j < n; j++) {

                    bool adjacent = false;

                    const EdgeNode* e = g.getAdjacencyHead(i);

                    while (e) {

                        if (e->destinationIndex == j)
                            adjacent = true;

                        e = e->next;
                    }

                    out += (adjacent ? "1" : "0");

                    if (j + 1 == n)
                        out += "; ";
                    else
                        out += " ";
                }
            }

            out += "| Edge list: ";

            for (int i = 0; i < edgeCount; i++) {

                const Edge* e = g.getEdgeAt(i);

                if (e) {

                    out += std::to_string(e->fromID);
                    out += (e->directed ? "->" : "--");
                    out += std::to_string(e->toID);
                    out += "(w=";
                    out += std::to_string(e->weight);
                    out += ") ";
                }
            }

            ok = true;
            break;
        }

        case 2:

            out += "BFS then DFS executed from the Vault. F6 steps through recorded events. ";

            g.BFS(0, &events);
            g.DFS(0, &events);

            ok = events.getEventCount() > 0;

            break;

        case 3: {

            Dijkstra alg;

            ok = alg.findShortestPaths(g, 0, a, b, &events);

            out += "Dijkstra distances: ";

            for (int i = 0; i < n; i++) {
                out += std::to_string(i);
                out += "=";
                out += std::to_string(a[i]);
                out += " ";
            }

            break;
        }

        case 4: {

            BellmanFord alg;

            ok = alg.findShortestPaths(g, 0, a, b, &events);

            if (ok)
                out += "Bellman-Ford distances: ";
            else
                out += "Bellman-Ford detected a reachable negative cycle. ";

            for (int i = 0; i < n; i++) {
                out += std::to_string(i);
                out += "=";
                out += std::to_string(a[i]);
                out += " ";
            }

            break;
        }

        case 5: {

            Kruskal alg;

            ok = alg.findMST(g, resultEdges, count, total, &events);

            out += "Kruskal MST edges=";
            out += std::to_string(count);
            out += ", total weight=";
            out += std::to_string(total);

            break;
        }

        case 6: {

            Prim alg;

            ok = alg.findMST(g, 0, resultEdges, count, total, &events);

            out += "Prim MST edges=";
            out += std::to_string(count);
            out += ", total weight=";
            out += std::to_string(total);

            break;
        }

        case 7: {

            TopologicalSort alg;

            ok = alg.kahnSort(g, a, count, &events);

            if (ok)
                out += "Topological order: ";
            else
                out += "Directed cycle: no topological order. ";

            for (int i = 0; i < count; i++) {
                out += std::to_string(a[i]);
                out += " ";
            }

            break;
        }

        case 8: {

            Bipartite alg;

            ok = alg.checkBipartite(g, a, &events);

            if (ok) {

                out += "Graph is bipartite. ";

                for (int i = 0; i < n; i++) {
                    out += std::to_string(i);
                    out += ":";
                    out += std::to_string(a[i]);
                    out += " ";
                }
            }
            else {
                out += "Graph is not bipartite. ";
            }

            break;
        }

        case 9: {

            CriticalPoints alg;

            int bridges = 0;
            int arts = 0;

            int* art = new int[n];

            ok = alg.findCriticalPoints(
                g,
                resultEdges,
                bridges,
                art,
                arts,
                &events
            );

            out += "Critical-point analysis: bridges=";
            out += std::to_string(bridges);
            out += ", articulation points=";
            out += std::to_string(arts);

            delete[] art;

            break;
        }

        case 10: {

            EdmondsKarp alg;

            int flow = 0;
            int cuts = 0;

            int* flows = new int[edgeCount > 0 ? edgeCount : 1];

            ok = alg.findMaxFlow(
                g,
                0,
                n - 1,
                flow,
                resultEdges,
                cuts,
                flows,
                &events
            );

            out += "Maximum flow=";
            out += std::to_string(flow);
            out += ", min-cut edges=";
            out += std::to_string(cuts);

            delete[] flows;

            break;
        }

        default:

            summary = "Unknown mission.";

            delete[] a;
            delete[] b;
            delete[] resultEdges;

            return false;
        }

        summary = out;

        // Release dynamically allocated memory
        delete[] a;
        delete[] b;
        delete[] resultEdges;

        return ok;
    }
};
