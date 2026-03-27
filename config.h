#pragma once
#include <string>

using namespace std;

struct Config {
    int rows = 20, cols = 20;
    int maxTicks = 1000;
    int maxStations = 3;
    int clientsCount = 10;

    int drones = 3;
    int robots = 2;
    int scooters = 1;

    int totalPackages = 50;
    int spawnFrequency = 10;

    string mapMode = "FILE";

    static Config load(const string& filename);
};
