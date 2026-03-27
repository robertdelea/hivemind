#include "agentFactory.h"
#include "drone.h"
#include "robot.h"
#include "scooter.h"

Agent* createAgent(AgentKind kind, int r, int c) {
    if (kind == KIND_DRONE) return new Drone(r, c);
    if (kind == KIND_ROBOT) return new Robot(r, c);
    return new Scooter(r, c);
}
