#include "Validator.h"


bool Validator::containsID(
    const int values[],
    int count,
    int value
) const
{
    for (int i = 0; i < count; i++)
    {
        if (values[i] == value)
            return true;
    }

    return false;
}

int Validator::countComponents(
    const Graph& graph,
    int ignoredVertexIndex,
    int ignoredEdgeID
) const
{
    int vertexCount = graph.getVertexCount();

    bool* visited = new bool[vertexCount];
    int* queue = new int[vertexCount];

    for (int i = 0; i < vertexCount; i++)
        visited[i] = false;

    int componentCount = 0;

    for (int i = 0; i < vertexCount; i++)
    {
        if (i == ignoredVertexIndex || visited[i])
            continue;

        componentCount++;

        int front = 0;
        int rear = 0;

        queue[rear++] = i;
        visited[i] = true;

        while (front < rear)
        {
            int currentIndex = queue[front++];

            const EdgeNode* current =
                graph.getAdjacencyHead(currentIndex);

            while (current != nullptr)
            {
                int neighbourIndex = current->destinationIndex;

                if (current->edgeID != ignoredEdgeID &&
                    neighbourIndex != ignoredVertexIndex &&
                    !visited[neighbourIndex])
                {
                    visited[neighbourIndex] = true;
                    queue[rear++] = neighbourIndex;
                }

                current = current->next;
            }
        }
    }

    delete[] visited;
    delete[] queue;

    return componentCount;
}

bool Validator::validateTraversal(
    const Graph& graph,
    int startVertexID,
    const int order[],
    int orderCount,
    const int parents[]
) const
{
    int vertexCount = graph.getVertexCount();

    if (order == nullptr ||
        parents == nullptr ||
        vertexCount == 0 ||
        orderCount <= 0 ||
        orderCount > vertexCount)
    {
        return false;
    }

    int startIndex = graph.getVertexIndexByID(startVertexID);

    if (startIndex == -1 || order[0] != startVertexID)
        return false;

    // Store each visited vertex's position in the submitted order.
    int* positions = new int[vertexCount];

    for (int i = 0; i < vertexCount; i++)
        positions[i] = -1;

    bool valid = true;

    for (int i = 0; i < orderCount; i++)
    {
        int currentIndex = graph.getVertexIndexByID(order[i]);

        if (currentIndex == -1 || positions[currentIndex] != -1)
        {
            valid = false;
            break;
        }

        positions[currentIndex] = i;
    }

    // The starting vertex must not have a parent.
    if (valid && parents[startIndex] != -1)
        valid = false;

    // Every other visited vertex must have a real incoming
    // traversal-tree edge from a vertex visited earlier.
    for (int i = 1; i < orderCount && valid; i++)
    {
        int currentIndex = graph.getVertexIndexByID(order[i]);
        int parentIndex = parents[currentIndex];

        if (parentIndex < 0 ||
            parentIndex >= vertexCount ||
            positions[parentIndex] < 0 ||
            positions[parentIndex] >= i)
        {
            valid = false;
            break;
        }

        bool parentEdgeExists = false;

        const EdgeNode* edge =
            graph.getAdjacencyHead(parentIndex);

        while (edge != nullptr)
        {
            if (edge->destinationIndex == currentIndex)
            {
                parentEdgeExists = true;
                break;
            }

            edge = edge->next;
        }

        if (!parentEdgeExists)
            valid = false;
    }

    // Independently find every vertex reachable from the start.
    bool* reachable = new bool[vertexCount];
    int* pending = new int[vertexCount];

    for (int i = 0; i < vertexCount; i++)
        reachable[i] = false;

    int front = 0;
    int rear = 0;

    pending[rear++] = startIndex;
    reachable[startIndex] = true;

    while (front < rear)
    {
        int currentIndex = pending[front++];

        const EdgeNode* edge =
            graph.getAdjacencyHead(currentIndex);

        while (edge != nullptr)
        {
            int neighbourIndex = edge->destinationIndex;

            if (!reachable[neighbourIndex])
            {
                reachable[neighbourIndex] = true;
                pending[rear++] = neighbourIndex;
            }

            edge = edge->next;
        }
    }

    // The submitted order must contain every reachable vertex
    // and must not contain vertices outside the reachable set.
    for (int i = 0; i < vertexCount && valid; i++)
    {
        if (reachable[i] != (positions[i] != -1))
            valid = false;
    }

    delete[] positions;
    delete[] reachable;
    delete[] pending;

    return valid;
}

bool Validator::validateShortestPaths(
    const Graph& graph,
    int startVertexID,
    const int distances[],
    const int previous[]
) const
{
    const int INF = 1000000000;

    int vertexCount = graph.getVertexCount();
    int edgeCount = graph.getEdgeCount();

    if (distances == nullptr || previous == nullptr ||
        vertexCount == 0)
    {
        return false;
    }

    int startIndex = graph.getVertexIndexByID(startVertexID);

    if (startIndex == -1)
        return false;

    if (distances[startIndex] != 0 ||
        previous[startIndex] != -1)
    {
        return false;
    }

    // Check every predecessor and its path.

    for (int i = 0; i < vertexCount; i++)
    {
        if (i == startIndex)
            continue;

        if (distances[i] == INF)
        {
            if (previous[i] != -1)
                return false;

            continue;
        }

        if (previous[i] < 0 ||
            previous[i] >= vertexCount ||
            distances[previous[i]] == INF)
        {
            return false;
        }

        bool parentEdgeExists = false;

        const EdgeNode* edge =
            graph.getAdjacencyHead(previous[i]);

        while (edge != nullptr)
        {
            if (edge->destinationIndex == i)
            {
                parentEdgeExists = true;

                long long calculatedDistance =
                    (long long)distances[previous[i]] + edge->weight;

                if (calculatedDistance != distances[i])
                    return false;

                break;
            }

            edge = edge->next;
        }

        if (!parentEdgeExists)
            return false;

        // Ensure the predecessor chain reaches the start.
        int current = i;
        int steps = 0;

        while (current != startIndex && steps < vertexCount)
        {
            current = previous[current];

            if (current < 0 || current >= vertexCount)
                return false;

            steps++;
        }

        if (current != startIndex)
            return false;
    }

    // Check that no edge can improve a submitted distance.

    for (int i = 0; i < edgeCount; i++)
    {
        const Edge* edge = graph.getEdgeAt(i);

        int fromIndex =
            graph.getVertexIndexByID(edge->fromID);

        int toIndex =
            graph.getVertexIndexByID(edge->toID);

        if (fromIndex == -1 || toIndex == -1)
            return false;

        if (distances[fromIndex] != INF)
        {
            long long possibleDistance =
                (long long)distances[fromIndex] + edge->weight;

            if (possibleDistance < distances[toIndex])
                return false;
        }

        if (!edge->directed && distances[toIndex] != INF)
        {
            long long possibleDistance =
                (long long)distances[toIndex] + edge->weight;

            if (possibleDistance < distances[fromIndex])
                return false;
        }
    }

    return true;
}

bool Validator::validateMST(
    const Graph& graph,
    const Edge mstEdges[],
    int mstCount,
    int totalWeight,
    int expectedWeight
) const
{
    int vertexCount = graph.getVertexCount();
    int edgeCount = graph.getEdgeCount();

    if (vertexCount == 0 ||
        mstEdges == nullptr ||
        mstCount < 0 ||
        mstCount > edgeCount)
    {
        return false;
    }

    if (mstCount != vertexCount - 1 ||
        totalWeight != expectedWeight)
    {
        return false;
    }

    // MST requires an undirected graph.

    for (int i = 0; i < edgeCount; i++)
    {
        if (graph.getEdgeAt(i)->directed)
            return false;
    }

    int* parent = new int[vertexCount];
    int* rank = new int[vertexCount];

    for (int i = 0; i < vertexCount; i++)
    {
        parent[i] = i;
        rank[i] = 0;
    }

    int calculatedWeight = 0;
    bool valid = true;

    for (int i = 0; i < mstCount; i++)
    {
        const Edge& selected = mstEdges[i];

        if (selected.directed)
        {
            valid = false;
            break;
        }

        int fromIndex =
            graph.getVertexIndexByID(selected.fromID);

        int toIndex =
            graph.getVertexIndexByID(selected.toID);

        if (fromIndex == -1 || toIndex == -1)
        {
            valid = false;
            break;
        }

        // Confirm this edge actually belongs to the graph.

        bool originalEdgeFound = false;

        for (int j = 0; j < edgeCount; j++)
        {
            const Edge* original = graph.getEdgeAt(j);

            if (original->id == selected.id &&
                original->fromID == selected.fromID &&
                original->toID == selected.toID &&
                original->weight == selected.weight &&
                !original->directed)
            {
                originalEdgeFound = true;
                break;
            }
        }

        if (!originalEdgeFound)
        {
            valid = false;
            break;
        }

        // Find the first component root.

        int rootA = fromIndex;

        while (parent[rootA] != rootA)
            rootA = parent[rootA];

        // Find the second component root.

        int rootB = toIndex;

        while (parent[rootB] != rootB)
            rootB = parent[rootB];

        // Same root means this edge creates a cycle.

        if (rootA == rootB)
        {
            valid = false;
            break;
        }

        // Union by rank.

        if (rank[rootA] < rank[rootB])
        {
            parent[rootA] = rootB;
        }
        else if (rank[rootA] > rank[rootB])
        {
            parent[rootB] = rootA;
        }
        else
        {
            parent[rootB] = rootA;
            rank[rootA]++;
        }

        calculatedWeight += selected.weight;
    }

    if (calculatedWeight != totalWeight)
        valid = false;

    // Every vertex must belong to the same component.

    if (valid)
    {
        int root = 0;

        while (parent[root] != root)
            root = parent[root];

        for (int i = 1; i < vertexCount; i++)
        {
            int currentRoot = i;

            while (parent[currentRoot] != currentRoot)
                currentRoot = parent[currentRoot];

            if (currentRoot != root)
            {
                valid = false;
                break;
            }
        }
    }

    delete[] parent;
    delete[] rank;

    return valid;
}

bool Validator::validateTopologicalOrder(
    const Graph& graph,
    const int ordering[],
    int orderingCount
) const
{
    int vertexCount = graph.getVertexCount();
    int edgeCount = graph.getEdgeCount();

    if (ordering == nullptr ||
        orderingCount != vertexCount ||
        vertexCount == 0)
    {
        return false;
    }

    int* positions = new int[vertexCount];

    for (int i = 0; i < vertexCount; i++)
        positions[i] = -1;

    // Record the position of every vertex.

    for (int i = 0; i < orderingCount; i++)
    {
        int index = graph.getVertexIndexByID(ordering[i]);

        if (index == -1 || positions[index] != -1)
        {
            delete[] positions;
            return false;
        }

        positions[index] = i;
    }

    // Every edge must point forward in the ordering.

    bool valid = true;

    for (int i = 0; i < edgeCount; i++)
    {
        const Edge* edge = graph.getEdgeAt(i);

        if (!edge->directed)
        {
            valid = false;
            break;
        }

        int fromIndex =
            graph.getVertexIndexByID(edge->fromID);

        int toIndex =
            graph.getVertexIndexByID(edge->toID);

        if (fromIndex == -1 || toIndex == -1 ||
            positions[fromIndex] >= positions[toIndex])
        {
            valid = false;
            break;
        }
    }

    delete[] positions;

    return valid;
}

bool Validator::validateBipartiteColours(
    const Graph& graph,
    const int colours[]
) const
{
    int vertexCount = graph.getVertexCount();
    int edgeCount = graph.getEdgeCount();

    if (colours == nullptr || vertexCount == 0)
        return false;

    // Only undirected graphs are accepted.

    for (int i = 0; i < edgeCount; i++)
    {
        if (graph.getEdgeAt(i)->directed)
            return false;
    }

    // Every vertex must have colour 0 or 1.

    for (int i = 0; i < vertexCount; i++)
    {
        if (colours[i] != 0 && colours[i] != 1)
            return false;
    }

    // No edge may connect two vertices of the same colour.

    for (int i = 0; i < edgeCount; i++)
    {
        const Edge* edge = graph.getEdgeAt(i);

        int fromIndex =
            graph.getVertexIndexByID(edge->fromID);

        int toIndex =
            graph.getVertexIndexByID(edge->toID);

        if (fromIndex == -1 || toIndex == -1)
            return false;

        if (colours[fromIndex] == colours[toIndex])
            return false;
    }

    return true;
}

bool Validator::validateCriticalPoints(
    const Graph& graph,
    const Edge bridges[],
    int bridgeCount,
    const int articulationPoints[],
    int articulationCount
) const
{
    int vertexCount = graph.getVertexCount();
    int edgeCount = graph.getEdgeCount();

    if (vertexCount == 0 ||
        bridgeCount < 0 ||
        bridgeCount > edgeCount ||
        articulationCount < 0 ||
        articulationCount > vertexCount)
    {
        return false;
    }

    if ((bridgeCount > 0 && bridges == nullptr) ||
        (articulationCount > 0 && articulationPoints == nullptr))
    {
        return false;
    }

    // Critical points require an undirected graph.

    for (int i = 0; i < edgeCount; i++)
    {
        if (graph.getEdgeAt(i)->directed)
            return false;
    }

    int originalComponents =
        countComponents(graph, -1, -1);

    bool* actualBridges = new bool[edgeCount];
    bool* submittedBridges = new bool[edgeCount];

    bool* actualArticulation = new bool[vertexCount];
    bool* submittedArticulation = new bool[vertexCount];

    for (int i = 0; i < edgeCount; i++)
    {
        actualBridges[i] = false;
        submittedBridges[i] = false;
    }

    for (int i = 0; i < vertexCount; i++)
    {
        actualArticulation[i] = false;
        submittedArticulation[i] = false;
    }

    // Independently identify every actual bridge.

    for (int i = 0; i < edgeCount; i++)
    {
        int componentsWithoutEdge =
            countComponents(graph, -1, graph.getEdgeAt(i)->id);

        if (componentsWithoutEdge > originalComponents)
            actualBridges[i] = true;
    }

    // Independently identify articulation points.

    for (int i = 0; i < vertexCount; i++)
    {
        int componentsWithoutVertex =
            countComponents(graph, i, -1);

        if (componentsWithoutVertex > originalComponents)
            actualArticulation[i] = true;
    }

    bool valid = true;
    int actualBridgeCount = 0;
    int actualArticulationCount = 0;

    for (int i = 0; i < edgeCount; i++)
    {
        if (actualBridges[i])
            actualBridgeCount++;
    }

    for (int i = 0; i < vertexCount; i++)
    {
        if (actualArticulation[i])
            actualArticulationCount++;
    }

    if (bridgeCount != actualBridgeCount ||
        articulationCount != actualArticulationCount)
    {
        valid = false;
    }

    // Check the submitted bridge list.

    for (int i = 0; i < bridgeCount && valid; i++)
    {
        bool found = false;

        for (int j = 0; j < edgeCount; j++)
        {
            const Edge* original = graph.getEdgeAt(j);

            if (original->id == bridges[i].id &&
                original->fromID == bridges[i].fromID &&
                original->toID == bridges[i].toID &&
                original->weight == bridges[i].weight)
            {
                if (!actualBridges[j] || submittedBridges[j])
                {
                    valid = false;
                }
                else
                {
                    submittedBridges[j] = true;
                    found = true;
                }

                break;
            }
        }

        if (!found)
            valid = false;
    }

    // Check the submitted articulation point list.

    for (int i = 0; i < articulationCount && valid; i++)
    {
        int index =
            graph.getVertexIndexByID(articulationPoints[i]);

        if (index == -1 ||
            !actualArticulation[index] ||
            submittedArticulation[index])
        {
            valid = false;
        }
        else
        {
            submittedArticulation[index] = true;
        }
    }

    // Ensure no actual critical point was omitted.

    for (int i = 0; i < edgeCount && valid; i++)
    {
        if (actualBridges[i] != submittedBridges[i])
            valid = false;
    }

    for (int i = 0; i < vertexCount && valid; i++)
    {
        if (actualArticulation[i] != submittedArticulation[i])
            valid = false;
    }

    delete[] actualBridges;
    delete[] submittedBridges;
    delete[] actualArticulation;
    delete[] submittedArticulation;

    return valid;
}

bool Validator::validateMaxFlow(
    const Graph& graph,
    int sourceID,
    int sinkID,
    int maxFlow,
    const int edgeFlows[],
    const Edge minCutEdges[],
    int minCutCount
) const
{
    int vertexCount = graph.getVertexCount();
    int edgeCount = graph.getEdgeCount();

    if (vertexCount == 0 ||
        edgeFlows == nullptr ||
        minCutCount < 0 ||
        minCutCount > edgeCount ||
        (minCutCount > 0 && minCutEdges == nullptr) ||
        maxFlow < 0)
    {
        return false;
    }

    int sourceIndex = graph.getVertexIndexByID(sourceID);
    int sinkIndex = graph.getVertexIndexByID(sinkID);

    if (sourceIndex == -1 || sinkIndex == -1 ||
        sourceIndex == sinkIndex)
    {
        return false;
    }

    // Edmonds-Karp requires directed edges.

    for (int i = 0; i < edgeCount; i++)
    {
        if (!graph.getEdgeAt(i)->directed)
            return false;
    }

    int* balance = new int[vertexCount];

    for (int i = 0; i < vertexCount; i++)
        balance[i] = 0;

    bool valid = true;

    // Check capacity limits and flow conservation.

    for (int i = 0; i < edgeCount; i++)
    {
        const Edge* edge = graph.getEdgeAt(i);

        int fromIndex =
            graph.getVertexIndexByID(edge->fromID);

        int toIndex =
            graph.getVertexIndexByID(edge->toID);

        int flow = edgeFlows[i];

        if (fromIndex == -1 || toIndex == -1 ||
            flow < 0 || flow > edge->capacity)
        {
            valid = false;
            break;
        }

        balance[fromIndex] += flow;
        balance[toIndex] -= flow;
    }

    if (valid)
    {
        if (balance[sourceIndex] != maxFlow ||
            balance[sinkIndex] != -maxFlow)
        {
            valid = false;
        }

        for (int i = 0; i < vertexCount && valid; i++)
        {
            if (i != sourceIndex && i != sinkIndex &&
                balance[i] != 0)
            {
                valid = false;
            }
        }
    }

    // Find the source-side vertices in the residual network.

    bool* reachable = new bool[vertexCount];
    int* queue = new int[vertexCount];

    for (int i = 0; i < vertexCount; i++)
        reachable[i] = false;

    int front = 0;
    int rear = 0;

    reachable[sourceIndex] = true;
    queue[rear++] = sourceIndex;

    while (front < rear)
    {
        int currentIndex = queue[front++];

        for (int i = 0; i < edgeCount; i++)
        {
            const Edge* edge = graph.getEdgeAt(i);

            int fromIndex =
                graph.getVertexIndexByID(edge->fromID);

            int toIndex =
                graph.getVertexIndexByID(edge->toID);

            int flow = edgeFlows[i];

            // Forward residual capacity.

            if (fromIndex == currentIndex &&
                edge->capacity - flow > 0 &&
                !reachable[toIndex])
            {
                reachable[toIndex] = true;
                queue[rear++] = toIndex;
            }

            // Reverse residual capacity.

            if (toIndex == currentIndex &&
                flow > 0 &&
                !reachable[fromIndex])
            {
                reachable[fromIndex] = true;
                queue[rear++] = fromIndex;
            }
        }
    }

    // The sink must not be reachable after a maximum flow.

    if (reachable[sinkIndex])
        valid = false;

    // Check the submitted minimum-cut edges.

    bool* submittedCut = new bool[edgeCount];

    for (int i = 0; i < edgeCount; i++)
        submittedCut[i] = false;

    int calculatedCutCapacity = 0;
    int actualCutCount = 0;

    for (int i = 0; i < edgeCount; i++)
    {
        const Edge* edge = graph.getEdgeAt(i);

        int fromIndex =
            graph.getVertexIndexByID(edge->fromID);

        int toIndex =
            graph.getVertexIndexByID(edge->toID);

        if (reachable[fromIndex] && !reachable[toIndex])
        {
            calculatedCutCapacity += edge->capacity;
            actualCutCount++;
        }
    }

    if (actualCutCount != minCutCount)
        valid = false;

    for (int i = 0; i < minCutCount && valid; i++)
    {
        bool found = false;

        for (int j = 0; j < edgeCount; j++)
        {
            const Edge* original = graph.getEdgeAt(j);

            if (original->id == minCutEdges[i].id &&
                original->fromID == minCutEdges[i].fromID &&
                original->toID == minCutEdges[i].toID &&
                original->capacity == minCutEdges[i].capacity)
            {
                int fromIndex =
                    graph.getVertexIndexByID(original->fromID);

                int toIndex =
                    graph.getVertexIndexByID(original->toID);

                if (!reachable[fromIndex] ||
                    reachable[toIndex] ||
                    submittedCut[j])
                {
                    valid = false;
                }
                else
                {
                    submittedCut[j] = true;
                    found = true;
                }

                break;
            }
        }

        if (!found)
            valid = false;
    }

    if (calculatedCutCapacity != maxFlow)
        valid = false;

    delete[] balance;
    delete[] reachable;
    delete[] queue;
    delete[] submittedCut;

    return valid;
}