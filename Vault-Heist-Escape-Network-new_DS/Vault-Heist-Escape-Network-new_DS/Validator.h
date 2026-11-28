#pragma once
#include "Graph.h"

class Validator
{
private:
    int countComponents(
        const Graph& graph,
        int ignoredVertexIndex,
        int ignoredEdgeID
    ) const;

    bool containsID(
        const int values[],
        int count,
        int value
    ) const;

public:
    // parents[] is indexed by vertex index.
    // Each value is the parent vertex index; the start vertex uses -1.
    bool validateTraversal(
        const Graph& graph,
        int startVertexID,
        const int order[],
        int orderCount,
        const int parents[]
    ) const;

    bool validateShortestPaths(
        const Graph& graph,
        int startVertexID,
        const int distances[],
        const int previous[]
    ) const;

    bool validateMST(
        const Graph& graph,
        const Edge mstEdges[],
        int mstCount,
        int totalWeight,
        int expectedWeight
    ) const;

    bool validateTopologicalOrder(
        const Graph& graph,
        const int ordering[],
        int orderingCount
    ) const;

    bool validateBipartiteColours(
        const Graph& graph,
        const int colours[]
    ) const;

    bool validateCriticalPoints(
        const Graph& graph,
        const Edge bridges[],
        int bridgeCount,
        const int articulationPoints[],
        int articulationCount
    ) const;

    bool validateMaxFlow(
        const Graph& graph,
        int sourceID,
        int sinkID,
        int maxFlow,
        const int edgeFlows[],
        const Edge minCutEdges[],
        int minCutCount
    ) const;
};
