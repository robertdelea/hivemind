#pragma once
#include "map.h"
#include <string>

using namespace std;

Map loadMapFromFile(const string& filename, int rows, int cols);
bool validateConnectivity(const Map& m);

int bfsDistance(const Map& m, Pos start, Pos goal);

// daca ignoreWalls = true, peretii se traverseaza( asta pentru drone )
int bfsDistance(const Map& m, Pos start, Pos goal, bool ignoreWalls);

Pos bfsNextStep(const Map& m, Pos start, Pos goal);

// daca ignoreWalls = true, peretii se traverseaza( asta pentru drone )
Pos bfsNextStep(const Map& m, Pos start, Pos goal, bool ignoreWalls);
