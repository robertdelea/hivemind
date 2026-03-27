#pragma once
#include "map.h"
#include <string>
#include <vector>

using namespace std;

enum AgentState { IDLE, MOVING, CHARGING, DEAD };
enum AgentKind  { KIND_DRONE, KIND_ROBOT, KIND_SCOOTER };

// clasa de baza abstracta pentru agenti
// mostenire: Drone, Robot, Scooter
// polimorfism: metode virtuale pure pentru specificatiile fiecarui tip de agent
// incapsulare: atributele sunt protejate, acces prin metode publice
class Agent {
protected:
    AgentKind kind;
    Pos pos;

    int battery = 0;
    AgentState state = IDLE;

    struct Task {
        int packageId;
        Pos dest;
    };
    vector<Task> cargo;

public:
    Agent(AgentKind k, int r, int c) : kind(k), pos{r,c} {}
    virtual ~Agent() {}

    AgentKind getKind() const { return kind; }
    Pos getPos() const { return pos; }
    AgentState getState() const { return state; }
    int getBattery() const { return battery; }

    int getMaxBattery() const { return maxBattery(); }
    int getSpeed() const { return speed(); }
    int getCapacity() const { return capacity(); }

    bool hasTask() const { return !cargo.empty(); }
    bool hasFreeCapacity() const { return (int)cargo.size() < capacity(); }
    int getTaskPackageId() const { return cargo.empty() ? -1 : cargo.front().packageId; }

    bool assignTask(int packageId, Pos dest);
    void clearTask();                         
    void popDeliveredTask();                 
    bool reachedTaskDest() const;

    virtual int costPerTick() const = 0;
    virtual int batteryDrainPerTick() const = 0;
    virtual int maxBattery() const = 0;
    virtual int speed() const = 0;
    virtual int capacity() const = 0;
    virtual bool ignoreWalls() const { return false; }

    int chargePerTick() const { return (maxBattery() + 3) / 4; } // 25% din maxBattery per tick

    void step(const Map& m);

    void initBatteryFull() { battery = maxBattery(); }

protected:
    bool tryMoveOneStepToward(const Map& m, Pos target);

    bool isOnChargingCell(const Map& m) const;
    Pos nearestChargingCell(const Map& m) const;
    int travelTicksForCells(int cellDist) const;
};
