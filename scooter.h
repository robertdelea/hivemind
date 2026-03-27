#pragma once
#include "agent.h"

// clasa derivata pentru scutere, mostenire din Agent si polimorfism
// suprascrie paramterii specifici scuterelor electrice
class Scooter : public Agent {
public:
    Scooter(int r, int c) : Agent(KIND_SCOOTER, r, c) {}
    int costPerTick() const override { return 4; }
    int batteryDrainPerTick() const override { return 5; }
    int maxBattery() const override { return 200; }
    int speed() const override { return 2; }
    int capacity() const override { return 2; }
};
