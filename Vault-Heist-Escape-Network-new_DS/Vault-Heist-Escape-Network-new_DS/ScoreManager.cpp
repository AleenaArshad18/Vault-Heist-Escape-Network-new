#include "ScoreManager.h"

ScoreManager::ScoreManager()
{
    for (int i = 0; i <= MAX_MISSIONS; i++)
    {
        missionCompleted[i] = false;
        missionStars[i] = 0;
    }

    currentMissionID = 0;
    currentHeat = 0;
    heatLimit = 0;
    mistakeCount = 0;
    referenceCost = 0;
    currentStars = 0;

    heatEnabled = false;
    missionActive = false;
    missionFailed = false;

    completedMissionCount = 0;
    totalStars = 0;
}

bool ScoreManager::completeMissionWithStars(int stars)
{
    if (!missionActive || stars < 1 || stars > 3)
        return false;

    currentStars = stars;

    if (!missionCompleted[currentMissionID])
    {
        missionCompleted[currentMissionID] = true;
        completedMissionCount++;
    }

    if (currentStars > missionStars[currentMissionID])
    {
        totalStars -= missionStars[currentMissionID];
        missionStars[currentMissionID] = currentStars;
        totalStars += currentStars;
    }

    missionActive = false;
    missionFailed = false;

    return true;
}

void ScoreManager::resetCurrentAttempt()
{
    currentHeat = 0;
    mistakeCount = 0;
    currentStars = 0;
    missionFailed = false;
}

bool ScoreManager::startMission(
    int missionID,
    bool isRouteMission,
    bool hasNonNegativeWeights,
    int referenceOptimalCost
)
{
    if (missionID < 1 || missionID > MAX_MISSIONS)
        return false;

    if (referenceOptimalCost < 0)
        return false;

    currentMissionID = missionID;
    referenceCost = referenceOptimalCost;

    heatEnabled = isRouteMission && hasNonNegativeWeights;

    if (heatEnabled)
    {
        // ceil(1.5 * reference cost) + 2, using integer arithmetic.
        heatLimit = ((3 * referenceCost + 1) / 2) + 2;
    }
    else
    {
        heatLimit = 0;
    }

    resetCurrentAttempt();
    missionActive = true;

    return true;
}

bool ScoreManager::recordHeat(int amount)
{
    if (!missionActive || !heatEnabled || amount < 0)
        return false;

    currentHeat += amount;

    if (currentHeat > heatLimit)
    {
        missionFailed = true;
        missionActive = false;
        currentStars = 0;
        return false;
    }

    return true;
}

bool ScoreManager::recordMistake()
{
    if (!missionActive)
        return false;

    mistakeCount++;
    return true;
}

bool ScoreManager::completeMission(bool validResult, bool optimalResult)
{
    if (!missionActive)
        return false;

    if (!validResult || (heatEnabled && currentHeat > heatLimit))
    {
        missionFailed = true;
        missionActive = false;
        currentStars = 0;
        return false;
    }

    if (optimalResult && mistakeCount == 0)
    {
        currentStars = 3;
    }
    else if (heatEnabled)
    {
        // 2 stars: route cost is at most 125% of the reference cost,
        // with no more than one mistake.
        bool withinRouteRange =
            (currentHeat * 4 <= referenceCost * 5);

        if (withinRouteRange && mistakeCount <= 1)
            currentStars = 2;
        else
            currentStars = 1;
    }
    else if (optimalResult && mistakeCount <= 1)
    {
        currentStars = 2;
    }
    else
    {
        currentStars = 1;
    }

    if (!missionCompleted[currentMissionID])
    {
        missionCompleted[currentMissionID] = true;
        completedMissionCount++;
    }

    if (currentStars > missionStars[currentMissionID])
    {
        totalStars -= missionStars[currentMissionID];
        missionStars[currentMissionID] = currentStars;
        totalStars += currentStars;
    }

    missionActive = false;
    missionFailed = false;

    return true;
}

void ScoreManager::restartMission()
{
    if (currentMissionID == 0)
        return;

    resetCurrentAttempt();
    missionActive = true;
}

int ScoreManager::getCurrentMissionID() const
{
    return currentMissionID;
}

int ScoreManager::getCurrentHeat() const
{
    return currentHeat;
}

int ScoreManager::getHeatLimit() const
{
    return heatLimit;
}

int ScoreManager::getRemainingHeat() const
{
    if (!heatEnabled)
        return 0;

    int remaining = heatLimit - currentHeat;

    if (remaining < 0)
        return 0;

    return remaining;
}

int ScoreManager::getMistakeCount() const
{
    return mistakeCount;
}

int ScoreManager::getCurrentStars() const
{
    return currentStars;
}

int ScoreManager::getMissionStars(int missionID) const
{
    if (missionID < 1 || missionID > MAX_MISSIONS)
        return 0;

    return missionStars[missionID];
}

bool ScoreManager::isMissionCompleted(int missionID) const
{
    if (missionID < 1 || missionID > MAX_MISSIONS)
        return false;

    return missionCompleted[missionID];
}

int ScoreManager::getCompletedMissionCount() const
{
    return completedMissionCount;
}

int ScoreManager::getTotalStars() const
{
    return totalStars;
}

bool ScoreManager::isHeatEnabled() const
{
    return heatEnabled;
}

bool ScoreManager::isMissionActive() const
{
    return missionActive;
}

bool ScoreManager::isMissionFailed() const
{
    return missionFailed;
}
