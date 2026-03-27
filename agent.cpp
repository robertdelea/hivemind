#include "agent.h"
#include "mapGen.h"

#include <limits>

using namespace std;

bool Agent::assignTask(int packageId, Pos dest) {
    if (!hasFreeCapacity()) return false;
    cargo.push_back(Task{packageId, dest});
    if (state == IDLE && !(pos.r == dest.r && pos.c == dest.c)) state = MOVING;
    return true;
}

void Agent::clearTask() {
    cargo.clear();
}

void Agent::popDeliveredTask() {
    if (!cargo.empty()) cargo.erase(cargo.begin());
}

bool Agent::reachedTaskDest() const {
    if (cargo.empty()) return false;
    return (pos.r == cargo.front().dest.r && pos.c == cargo.front().dest.c);
}

bool Agent::isOnChargingCell(const Map& m) const {
    if (pos.r == m.base.r && pos.c == m.base.c) return true;
    for (auto s : m.stations) {
        if (s.r == pos.r && s.c == pos.c) return true;
    }
    return false;
}

int Agent::travelTicksForCells(int cellDist) const {
    int sp = speed();
    if (sp <= 0) sp = 1;
    return (cellDist + sp - 1) / sp; 
}

Pos Agent::nearestChargingCell(const Map& m) const {
    Pos best = m.base;
    int bestDist = bfsDistance(m, pos, m.base, ignoreWalls());
    if (bestDist < 0) bestDist = numeric_limits<int>::max() / 4;

    for (auto s : m.stations) {
        int d = bfsDistance(m, pos, s, ignoreWalls());
        if (d >= 0 && d < bestDist) {
            bestDist = d;
            best = s;
        }
    }
    return best;
}

bool Agent::tryMoveOneStepToward(const Map& m, Pos target) {
    Pos nxt = bfsNextStep(m, pos, target, ignoreWalls());
    if (nxt.r == pos.r && nxt.c == pos.c) return false;
    pos = nxt;
    return true;
}

void Agent::step(const Map& m) {
    if (state == DEAD) 
        return;
    if (state == IDLE && isOnChargingCell(m)) {
        if (battery < maxBattery()) {
            battery += chargePerTick();
            if (battery > maxBattery()) battery = maxBattery();
        }
        return;
    }

    // consumare baterie (doar cand nu incarca)
    if (state != CHARGING) {
        battery -= batteryDrainPerTick();
        if (battery <= 0) {
            // bateria atinge nivel 0 si nu e la B sau S, agent dead
            if (!isOnChargingCell(m)) {
                state = DEAD;
                battery = 0;
                return;
            }
            // pe B sau S, da charging 
            battery = 0;
            state = CHARGING;
        }
    }

    // charging 
    if (state == CHARGING) {
        battery += chargePerTick();

        if (battery >= maxBattery()) {
            battery = maxBattery();
            // daca nu are task, ramane idle pe loc
            if (cargo.empty() && pos.r == m.base.r && pos.c == m.base.c) state = IDLE;
            else state = MOVING;
        }
        return;
    }

    // se decide target ul agentului
    Pos target = m.base;
    bool hasWork = !cargo.empty();
    if (hasWork) target = cargo.front().dest;

    // daca nu e incarcat la maxim si e pe B sau S, poate sa ramane sa se incarce
    if (isOnChargingCell(m) && battery < maxBattery()) {
        if (!hasWork || battery < (maxBattery() * 60) / 100) {
            state = CHARGING;
            return;
        }
    }

    // daca nu are baterie suficienta, merge la cel mai apropiat S sau B
    Pos nearest = nearestChargingCell(m);
    int distToCharge = bfsDistance(m, pos, nearest, ignoreWalls());
    if (distToCharge >= 0) {
        int ticksToCharge = travelTicksForCells(distToCharge);
        int need = ticksToCharge * batteryDrainPerTick();

        if (battery <= need + batteryDrainPerTick()) {
            target = nearest;
        }
    }

    // miscarea catre target
    state = (cargo.empty() && pos.r == m.base.r && pos.c == m.base.c) ? IDLE : MOVING;
    if (state == IDLE) return;

    int sp = speed();
    if (sp < 1) sp = 1;

    for (int i = 0; i < sp; i++) {
        if (pos.r == target.r && pos.c == target.c) break;
        if (!tryMoveOneStepToward(m, target)) break;
    }
}
