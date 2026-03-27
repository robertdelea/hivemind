#pragma once
#include "map.h"

enum PackageStatus { WAITING, ASSIGNED, DELIVERED, EXPIRED };

// structura pentru pachete, separa datele dinamice de datele statice
struct Package {
    int id = 0;
    Pos dest{0,0};

    int reward = 0;
    int spawnTick = 0;
    int deadlineTick = 0;
    int deliveredTick = -1;

    PackageStatus status = WAITING;
};
