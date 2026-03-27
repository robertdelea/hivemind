#pragma once
#include "agent.h"

// clasa derivata pentru drone, mostenire din Agent si polimorfism
// suprascrie paramterii si ignoreWalls pentru deplasarea aeriana
class Drone : public Agent {
public:
    Drone(int r, int c) : Agent(KIND_DRONE, r, c) {}
    int costPerTick() const override { return 15; }
    int batteryDrainPerTick() const override { return 10; }
    int maxBattery() const override { return 100; }
    int speed() const override { return 3; }
    int capacity() const override { return 1; }
    bool ignoreWalls() const override { return true; }
};
