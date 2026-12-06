#pragma once

#include "Graph.h"

class ScoutDistricts
{
public:
    static const int MAX_NODES = 10;
    static const int MAX_CHECKS = 100;

    struct CycleCheck
    {
        int current;
        int parent;
        int neighbour;
        int correctAnswer;
        int visitedMask;
    };

    void changeStage(int newStage, const Graph* newGraph);

private:
    bool dfsStartScouted;
    const Graph* graph;

    int stage;
    int mistakeCount[4];

    bool completed[4];
    bool done[MAX_NODES];
    bool waiting[MAX_NODES];
    bool onStack[MAX_NODES];

    int visitOrder[MAX_NODES];
    int visitCount;

    int queue[MAX_NODES];
    int queueFront;
    int queueRear;

    int stack[MAX_NODES];
    int stackTop;

    int parents[MAX_NODES];

    int componentIDs[MAX_NODES];
    int componentCount;

    int floodQueue[MAX_NODES];
    int floodFront;
    int floodRear;
    int floodLayerEnd;
    float floodTimer;
    bool floodRunning;

    CycleCheck checks[MAX_CHECKS];
    int checkCount;
    int currentCheck;

    bool cycleFound;
    int cycleNodes[MAX_NODES + 1];
    int cycleNodeCount;

    int componentAnswer;
    bool awaitingComponentAnswer;

    bool hasUnvisitedNeighbour(int vertexID) const;
    int getLowestUnvisitedNeighbour(int vertexID) const;

    void resetNodeStates();
    void prepareBFS();
    void prepareDFS();
    void prepareCycleChecks();

    void buildCycleDFS(
        int current,
        int parent,
        bool visited[]
    );

    void addCycleCheck(
        int current,
        int parent,
        int neighbour,
        int answer,
        bool visited[]
    );

    void buildCyclePath(int current, int ancestor);

public:
    ScoutDistricts();

    void start(const Graph* newGraph, int startingStage = 1);
    void setGraph(const Graph* newGraph);

    void restartStage();

    bool scout(int vertexID);
    bool backtrack();

    bool answerCycle(int answer);
    bool answerComponents(int answer);

    void update(float deltaTime);

    int getStage() const;
    int getMistakes() const;
    int getMistakes(int stageNumber) const;

    bool isStageComplete() const;
    bool isLevelComplete() const;
    bool isFloodRunning() const;
    bool isWaitingForComponentAnswer() const;

    int getVisitCount() const;
    int getVisitAt(int index) const;

    int getQueueCount() const;
    int getQueueAt(int index) const;

    int getStackCount() const;
    int getStackAt(int index) const;

    bool isDone(int vertexID) const;
    bool isWaiting(int vertexID) const;
    bool isOnStack(int vertexID) const;

    int getComponentID(int vertexID) const;
    int getComponentCount() const;

    int getCurrentCheckIndex() const;
    int getCheckCount() const;
    const CycleCheck* getCurrentCheck() const;

    int getCycleNodeCount() const;
    int getCycleNodeAt(int index) const;

    bool isCycleFound() const;

    int getCurrentNode() const;
    int getParentNode(int vertexID) const;

    int getCorrectComponentAnswer() const;

    const char* getStageName() const;
    const char* getObjective() const;
};