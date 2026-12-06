#pragma once

class ScoreManager
{
private:
    static const int MAX_MISSIONS = 10;

    bool missionCompleted[MAX_MISSIONS + 1];
    int missionStars[MAX_MISSIONS + 1];

    int currentMissionID;
    int currentHeat;
    int heatLimit;
    int mistakeCount;
    int referenceCost;
    int currentStars;

    bool heatEnabled;
    bool missionActive;
    bool missionFailed;

    int completedMissionCount;
    int totalStars;

    void resetCurrentAttempt();

public:
    ScoreManager();
    bool completeMissionWithStars(int stars);
    ScoreManager(const ScoreManager& other) = delete;
    ScoreManager& operator=(const ScoreManager& other) = delete;

    bool startMission(
        int missionID,
        bool isRouteMission,
        bool hasNonNegativeWeights,
        int referenceOptimalCost
    );

    bool recordHeat(int amount);
    bool recordMistake();

    bool completeMission(bool validResult, bool optimalResult);
    void restartMission();

    int getCurrentMissionID() const;
    int getCurrentHeat() const;
    int getHeatLimit() const;
    int getRemainingHeat() const;
    int getMistakeCount() const;
    int getCurrentStars() const;

    int getMissionStars(int missionID) const;
    bool isMissionCompleted(int missionID) const;
    int getCompletedMissionCount() const;
    int getTotalStars() const;

    bool isHeatEnabled() const;
    bool isMissionActive() const;
    bool isMissionFailed() const;
};
