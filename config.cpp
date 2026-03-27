#include "config.h"
#include <fstream>
#include <stdexcept>
#include <cctype>
#include <vector>

using namespace std;

static string trim(const string& s) {
    int i = 0, j = (int)s.size() - 1;
    while (i <= j && isspace((unsigned char)s[i])) i++;
    while (j >= i && isspace((unsigned char)s[j])) j--;
    if (i > j) return "";
    return s.substr(i, j - i + 1);
}

static vector<string> splitSpaces(const string& s) {
    vector<string> out;
    string idx;
    for (char ch : s) {
        if (isspace((unsigned char)ch)) {
            if (!idx.empty()) { out.push_back(idx); idx.clear(); }
        } else idx.push_back(ch);
    }
    if (!idx.empty()) out.push_back(idx);
    return out;
}

Config Config::load(const string& filename) {
    ifstream fin(filename.c_str());
    if (!fin) throw runtime_error("Nu pot deschide " + filename); // exceptie daca fisierul nu se poate deschide

    Config cfg;
    string line;
    while (getline(fin, line)) {
        size_t pcom = line.find("//");
        if (pcom != string::npos) line = line.substr(0, pcom);

        line = trim(line);
        if (line.empty()) continue;

        size_t pos = line.find(':');
        if (pos == string::npos) continue;

        string key = trim(line.substr(0, pos));
        string val = trim(line.substr(pos + 1));
        auto toks = splitSpaces(val);

        if (key == "MAP_SIZE") {
            if (toks.size() >= 2) { cfg.rows = stoi(toks[0]); cfg.cols = stoi(toks[1]); }
        } else if (key == "MAX_TICKS") {
            if (!toks.empty()) cfg.maxTicks = stoi(toks[0]);
        } else if (key == "MAX_STATIONS") {
            if (!toks.empty()) cfg.maxStations = stoi(toks[0]);
        } else if (key == "CLIENTS_COUNT") {
            if (!toks.empty()) cfg.clientsCount = stoi(toks[0]);
        } else if (key == "DRONES") {
            if (!toks.empty()) cfg.drones = stoi(toks[0]);
        } else if (key == "ROBOTS") {
            if (!toks.empty()) cfg.robots = stoi(toks[0]);
        } else if (key == "SCOOTERS") {
            if (!toks.empty()) cfg.scooters = stoi(toks[0]);
        } else if (key == "TOTAL_PACKAGES") {
            if (!toks.empty()) cfg.totalPackages = stoi(toks[0]);
        } else if (key == "SPAWN_FREQUENCY") {
            if (!toks.empty()) cfg.spawnFrequency = stoi(toks[0]);
        } else if (key == "MAP_MODE") {
            if (!toks.empty()) cfg.mapMode = toks[0];
        }
    }

    return cfg;
}
