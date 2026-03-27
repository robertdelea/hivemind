#pragma once
#include <vector>
#include <string>
#include <iostream>

using namespace std;

struct Pos {
    int r, c;
};

// map contine grid-ul si locatiile statice
// incapsulare a reprezentarii mediului de simulare
struct Map {
    int rows = 0;
    int cols = 0;
    vector<string> grid;

    Pos base{ -1, -1 };
    vector<Pos> stations;
    vector<Pos> destinations;
    bool inBounds(int r, int c) const {
        return r >= 0 && r < rows && c >= 0 && c < cols;
    }

    bool passable(int r, int c) const {
        if (!inBounds(r, c)) return false;
        return grid[r][c] != '#';
    }

    void print() const {
        for (int r = 0; r < rows; r++) {
            for (int c = 0; c < cols; c++) cout << grid[r][c];
            cout << "\n";
        }
    }
};
