#include "ScoutDistricts.h"

ScoutDistricts::ScoutDistricts()
{
    graph = nullptr;
    stage = 1;
    dfsStartScouted = false;

    for (int i = 0; i < 4; i++)
    {
        mistakeCount[i] = 0;
        completed[i] = false;
    }

    resetNodeStates();
}

void ScoutDistricts::changeStage(
    int newStage,
    const Graph* newGraph)
{
    stage = newStage;
    graph = newGraph;

    // Keep mistakes already recorded in previous stages.
    resetNodeStates();

    if (stage == 1)
        prepareBFS();

    else if (stage == 2)
        prepareDFS();

    else if (stage == 4)
        prepareCycleChecks();
}

void ScoutDistricts::resetNodeStates()
{
    visitCount = 0;

    queueFront = 0;
    queueRear = 0;

    stackTop = -1;
    dfsStartScouted = false;
    componentCount = 0;

    floodFront = 0;
    floodRear = 0;
    floodLayerEnd = 0;
    floodTimer = 0.f;
    floodRunning = false;

    checkCount = 0;
    currentCheck = 0;

    cycleFound = false;
    cycleNodeCount = 0;

    componentAnswer = 0;
    awaitingComponentAnswer = false;

    for (int i = 0; i < MAX_NODES; i++)
    {
        done[i] = false;
        waiting[i] = false;
        onStack[i] = false;

        parents[i] = -1;
        componentIDs[i] = 0;
        visitOrder[i] = -1;
    }
}

void ScoutDistricts::start(const Graph* newGraph, int startingStage)
{
    graph = newGraph;
    stage = startingStage;

    for (int i = 0; i < 4; i++)
    {
        mistakeCount[i] = 0;
        completed[i] = false;
    }

    restartStage();
}

void ScoutDistricts::setGraph(const Graph* newGraph)
{
    graph = newGraph;
}

void ScoutDistricts::restartStage()
{
    resetNodeStates();

    if (!graph || graph->getVertexCount() > MAX_NODES)
        return;

    if (stage == 1)
        prepareBFS();

    else if (stage == 2)
        prepareDFS();

    else if (stage == 4)
        prepareCycleChecks();
}

void ScoutDistricts::prepareBFS()
{
    // BFS starts with Vault waiting in the queue.
    // A queue is FIFO: the first discovered vertex is processed first.
    queue[queueRear++] = 0;
    waiting[0] = true;
}

void ScoutDistricts::prepareDFS()
{
    stack[++stackTop] = 0;
    onStack[0] = true;
    parents[0] = -1;

    // Vault is the first DFS discovery.
    // The player must physically scout it before continuing.
    dfsStartScouted = false;
}

bool ScoutDistricts::hasUnvisitedNeighbour(int vertexID) const
{
    if (!graph)
        return false;

    int index = graph->getVertexIndexByID(vertexID);

    if (index < 0)
        return false;

    const EdgeNode* edge = graph->getAdjacencyHead(index);

    while (edge)
    {
        const Vertex* neighbour =
            graph->getVertexAt(edge->destinationIndex);

        if (neighbour && !done[neighbour->id] &&
            !onStack[neighbour->id])
            return true;

        edge = edge->next;
    }

    return false;
}

int ScoutDistricts::getLowestUnvisitedNeighbour(int vertexID) const
{
    if (!graph)
        return -1;

    int index = graph->getVertexIndexByID(vertexID);

    if (index < 0)
        return -1;

    const EdgeNode* edge = graph->getAdjacencyHead(index);

    int best = -1;

    while (edge)
    {
        const Vertex* neighbour =
            graph->getVertexAt(edge->destinationIndex);

        if (neighbour &&
            !done[neighbour->id] &&
            !onStack[neighbour->id])
        {
            if (best == -1 || neighbour->id < best)
                best = neighbour->id;
        }

        edge = edge->next;
    }

    return best;
}

bool ScoutDistricts::scout(int vertexID)
{
    if (!graph ||
        vertexID < 0 ||
        vertexID >= graph->getVertexCount() ||
        vertexID >= MAX_NODES)
        return false;

    if (stage == 1)
    {
        if (queueFront >= queueRear)
            return false;

        int expected = queue[queueFront];

        if (vertexID != expected)
        {
            mistakeCount[0]++;
            return false;
        }

        // Remove the front vertex from the FIFO queue.
        queueFront++;

        waiting[vertexID] = false;
        done[vertexID] = true;

        visitOrder[visitCount++] = vertexID;

        // Add unseen neighbours in ascending order.
        int index = graph->getVertexIndexByID(vertexID);
        const EdgeNode* edge = graph->getAdjacencyHead(index);

        while (edge)
        {
            const Vertex* neighbour =
                graph->getVertexAt(edge->destinationIndex);

            if (neighbour)
            {
                int id = neighbour->id;

                if (!done[id] && !waiting[id])
                {
                    queue[queueRear++] = id;
                    waiting[id] = true;
                }
            }

            edge = edge->next;
        }

        if (queueFront == queueRear)
            completed[0] = true;

        return true;
    }

    if (stage == 2)
    {
        if (!dfsStartScouted)
        {
            if (vertexID != 0)
            {
                mistakeCount[1]++;
                return false;
            }

            dfsStartScouted = true;
            visitOrder[visitCount++] = 0;

            return true;
        }

        if (stackTop < 0)
            return false;

        int top = stack[stackTop];

        if (vertexID == top)
        {
            mistakeCount[1]++;
            return false;
        }

        int expected = getLowestUnvisitedNeighbour(top);

        if (vertexID != expected)
        {
            mistakeCount[1]++;
            return false;
        }

        // DFS pushes one lowest-numbered unseen neighbour.
        parents[vertexID] = top;
        stack[++stackTop] = vertexID;
        onStack[vertexID] = true;

        visitOrder[visitCount++] = vertexID;

        return true;
    }

    if (stage == 3)
    {
        if (floodRunning || awaitingComponentAnswer)
            return false;

        if (componentIDs[vertexID] != 0)
        {
            mistakeCount[2]++;
            return false;
        }

        // The player chooses any unseen vertex.
        // We then flood its whole component using BFS.
        componentCount++;

        componentIDs[vertexID] = componentCount;

        floodFront = 0;
        floodRear = 0;

        floodQueue[floodRear++] = vertexID;

        floodLayerEnd = floodRear;
        floodTimer = 0.f;
        floodRunning = true;

        return true;
    }

    return false;
}

bool ScoutDistricts::backtrack()
{
    if (stage != 2 || stackTop < 0)
        return false;

    int top = stack[stackTop];

    // Backtracking is only allowed when the top has no
    // unvisited neighbour left to explore.
    if (hasUnvisitedNeighbour(top))
    {
        mistakeCount[1]++;
        return false;
    }

    onStack[top] = false;
    done[top] = true;

    stackTop--;

    if (stackTop < 0)
        completed[1] = true;

    return true;
}

void ScoutDistricts::update(float deltaTime)
{
    if (stage != 3 || !floodRunning || !graph)
        return;

    floodTimer += deltaTime;

    if (floodTimer < 0.5f)
        return;

    floodTimer -= 0.5f;

    // Process one BFS layer every half second.
    int layerEnd = floodLayerEnd;

    while (floodFront < layerEnd)
    {
        int current = floodQueue[floodFront++];

        int index = graph->getVertexIndexByID(current);
        const EdgeNode* edge = graph->getAdjacencyHead(index);

        while (edge)
        {
            const Vertex* neighbour =
                graph->getVertexAt(edge->destinationIndex);

            if (neighbour)
            {
                int id = neighbour->id;

                if (componentIDs[id] == 0)
                {
                    componentIDs[id] = componentCount;
                    floodQueue[floodRear++] = id;
                }
            }

            edge = edge->next;
        }
    }

    floodLayerEnd = floodRear;

    if (floodFront >= floodRear)
    {
        floodRunning = false;

        bool allColoured = true;

        for (int i = 0; i < graph->getVertexCount(); i++)
        {
            if (componentIDs[i] == 0)
                allColoured = false;
        }

        if (allColoured)
            awaitingComponentAnswer = true;
    }
}

bool ScoutDistricts::answerComponents(int answer)
{
    if (stage != 3 || !awaitingComponentAnswer)
        return false;

    if (answer != componentCount)
    {
        mistakeCount[2]++;
        return false;
    }

    componentAnswer = answer;
    awaitingComponentAnswer = false;
    completed[2] = true;

    return true;
}

void ScoutDistricts::prepareCycleChecks()
{
    bool visited[MAX_NODES] = {};

    for (int i = 0; i < MAX_NODES; i++)
        parents[i] = -1;

    buildCycleDFS(0, -1, visited);
}

void ScoutDistricts::addCycleCheck(
    int current,
    int parent,
    int neighbour,
    int answer,
    bool visited[])
{
    if (checkCount >= MAX_CHECKS)
        return;

    int mask = 0;

    for (int i = 0; i < graph->getVertexCount(); i++)
    {
        if (visited[i])
            mask |= (1 << i);
    }

    checks[checkCount].current = current;
    checks[checkCount].parent = parent;
    checks[checkCount].neighbour = neighbour;
    checks[checkCount].correctAnswer = answer;
    checks[checkCount].visitedMask = mask;

    checkCount++;
}

void ScoutDistricts::buildCycleDFS(
    int current,
    int parent,
    bool visited[])
{
    if (cycleFound)
        return;

    visited[current] = true;

    int index = graph->getVertexIndexByID(current);
    const EdgeNode* edge = graph->getAdjacencyHead(index);

    while (edge && !cycleFound)
    {
        const Vertex* neighbour =
            graph->getVertexAt(edge->destinationIndex);

        if (!neighbour)
        {
            edge = edge->next;
            continue;
        }

        int next = neighbour->id;

        if (next == parent)
        {
            addCycleCheck(current, parent, next, 2, visited);
        }
        else if (!visited[next])
        {
            addCycleCheck(current, parent, next, 1, visited);

            parents[next] = current;

            buildCycleDFS(next, current, visited);
        }
        else
        {
            addCycleCheck(current, parent, next, 3, visited);

            cycleFound = true;
            buildCyclePath(current, next);
            return;
        }

        edge = edge->next;
    }
}

void ScoutDistricts::buildCyclePath(int current, int ancestor)
{
    cycleNodeCount = 0;

    int node = current;

    cycleNodes[cycleNodeCount++] = current;

    while (node != ancestor && node != -1 &&
        cycleNodeCount < MAX_NODES)
    {
        node = parents[node];

        if (node != -1)
            cycleNodes[cycleNodeCount++] = node;
    }

    // Close the cycle by returning to the starting vertex.
    if (cycleNodeCount < MAX_NODES + 1)
        cycleNodes[cycleNodeCount++] = current;
}

bool ScoutDistricts::answerCycle(int answer)
{
    if (stage != 4 || currentCheck >= checkCount)
        return false;

    if (answer != checks[currentCheck].correctAnswer)
    {
        mistakeCount[3]++;
        return false;
    }

    if (answer == 3)
    {
        completed[3] = true;
        return true;
    }

    currentCheck++;

    if (currentCheck >= checkCount)
        completed[3] = true;

    return true;
}

int ScoutDistricts::getStage() const { return stage; }

int ScoutDistricts::getMistakes() const
{
    return getMistakes(stage);
}

int ScoutDistricts::getMistakes(int s) const
{
    if (s < 1 || s > 4)
        return 0;

    return mistakeCount[s - 1];
}

bool ScoutDistricts::isStageComplete() const
{
    return stage >= 1 && stage <= 4 && completed[stage - 1];
}

bool ScoutDistricts::isLevelComplete() const
{
    return completed[0] && completed[1] &&
        completed[2] && completed[3];
}

bool ScoutDistricts::isFloodRunning() const { return floodRunning; }

bool ScoutDistricts::isWaitingForComponentAnswer() const
{
    return awaitingComponentAnswer;
}

int ScoutDistricts::getVisitCount() const { return visitCount; }

int ScoutDistricts::getVisitAt(int i) const
{
    if (i < 0 || i >= visitCount)
        return -1;

    return visitOrder[i];
}

int ScoutDistricts::getQueueCount() const
{
    return queueRear - queueFront;
}

int ScoutDistricts::getQueueAt(int i) const
{
    if (i < 0 || i >= getQueueCount())
        return -1;

    return queue[queueFront + i];
}

int ScoutDistricts::getStackCount() const { return stackTop + 1; }

int ScoutDistricts::getStackAt(int i) const
{
    if (i < 0 || i > stackTop)
        return -1;

    return stack[i];
}

bool ScoutDistricts::isDone(int id) const
{
    return id >= 0 && id < MAX_NODES && done[id];
}

bool ScoutDistricts::isWaiting(int id) const
{
    return id >= 0 && id < MAX_NODES && waiting[id];
}

bool ScoutDistricts::isOnStack(int id) const
{
    return id >= 0 && id < MAX_NODES && onStack[id];
}

int ScoutDistricts::getComponentID(int id) const
{
    if (id < 0 || id >= MAX_NODES)
        return 0;

    return componentIDs[id];
}

int ScoutDistricts::getComponentCount() const
{
    return componentCount;
}

int ScoutDistricts::getCurrentCheckIndex() const
{
    return currentCheck;
}

int ScoutDistricts::getCheckCount() const
{
    return checkCount;
}

const ScoutDistricts::CycleCheck*
ScoutDistricts::getCurrentCheck() const
{
    if (currentCheck < 0 || currentCheck >= checkCount)
        return nullptr;

    return &checks[currentCheck];
}

int ScoutDistricts::getCycleNodeCount() const
{
    return cycleNodeCount;
}

int ScoutDistricts::getCycleNodeAt(int i) const
{
    if (i < 0 || i >= cycleNodeCount)
        return -1;

    return cycleNodes[i];
}

bool ScoutDistricts::isCycleFound() const { return cycleFound; }

int ScoutDistricts::getCurrentNode() const
{
    if (stage == 1 && queueFront < queueRear)
        return queue[queueFront];

    if (stage == 2 && stackTop >= 0)
        return stack[stackTop];

    const CycleCheck* check = getCurrentCheck();

    if (stage == 4 && check)
        return check->current;

    return -1;
}

int ScoutDistricts::getParentNode(int id) const
{
    if (id < 0 || id >= MAX_NODES)
        return -1;

    return parents[id];
}

int ScoutDistricts::getCorrectComponentAnswer() const
{
    return componentCount;
}

const char* ScoutDistricts::getStageName() const
{
    if (stage == 1) return "STAGE 1 - BFS";
    if (stage == 2) return "STAGE 2 - DFS";
    if (stage == 3) return "STAGE 3 - CONNECTED COMPONENTS";
    return "STAGE 4 - CYCLE DETECTION";
}

const char* ScoutDistricts::getObjective() const
{
    if (stage == 1) return "Scout the front of the queue.";
    if (stage == 2) return "Explore the lowest unvisited neighbour.";
    if (stage == 3) return "Discover every separate district group.";
    return "Classify each road during DFS cycle detection.";
}