#ifndef BOARD_H
#define BOARD_H

#include <string>

class ConfigParser;

// Conserva el terreno y los parametros fijos de una partida; solo ConfigParser lo construye.
class Board {
private:
    static const int maxRobots = 10;

    std::string name;
    int width;
    int height;
    int initialMomentum;
    int goalPosition;
    int robotCount;
    char robotSymbols[maxRobots];
    int initialPositions[maxRobots];
    int frictions[maxRobots];
    std::string terrain;
    bool gateGroups[26];
    bool switchGroups[26];
    int gateGroupCount;
    int gateCellCount;
    int switchCellCount;
    int safetyTimeSeconds;
    int poolLimit;
    std::string heuristicName;
    std::string orderPolicyName;

    Board();
    friend class ConfigParser;

public:
    std::string getName() const;
    int getWidth() const;
    int getHeight() const;
    int getCellCount() const;
    int getInitialMomentum() const;
    int getGoalPosition() const;

    int getRobotCount() const;
    char getRobotSymbol(int robotIndex) const;
    int getInitialPosition(int robotIndex) const;
    int getFriction(int robotIndex) const;
    int getRobotIndex(char robotSymbol) const;

    char getTerrain(int cellIndex) const;
    bool hasGateGroup(int groupIndex) const;
    bool hasSwitchGroup(int groupIndex) const;
    int getGateGroupCount() const;
    int getGateCellCount() const;
    int getSwitchCellCount() const;

    int getSafetyTimeSeconds() const;
    int getPoolLimit() const;
    std::string getHeuristicName() const;
    std::string getOrderPolicyName() const;
};

#endif