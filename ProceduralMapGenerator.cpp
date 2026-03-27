#include "ProceduralMapGenerator.h"
#include "mapGen.h"
#include <cstdlib>
#include <stdexcept>

using namespace std;

static int rndInt(int a, int b) { return a + (rand() % (b - a + 1)); }

Map ProceduralMapGenerator::generateOnce(const Config& cfg) {
    Map m;
    m.rows = cfg.rows;
    m.cols = cfg.cols;
    m.grid.assign(m.rows, string(m.cols, '.'));
    m.stations.clear();
    m.destinations.clear();

    // bordura zid
    for (int r = 0; r < m.rows; r++) { m.grid[r][0] = '#'; m.grid[r][m.cols - 1] = '#'; }
    for (int c = 0; c < m.cols; c++) { m.grid[0][c] = '#'; m.grid[m.rows - 1][c] = '#'; }

    // baza
    m.base = {1, 1};
    m.grid[m.base.r][m.base.c] = 'B';

    // ziduri
    int walls = (m.rows * m.cols) / 6;
    for (int i = 0; i < walls; i++) {
        int r = rndInt(1, m.rows - 2);
        int c = rndInt(1, m.cols - 2);
        if (m.grid[r][c] == '.') m.grid[r][c] = '#';
    }

    // statii
    for (int i = 0; i < cfg.maxStations; i++) {
        for (int t = 0; t < 500; t++) {
            int r = rndInt(1, m.rows - 2);
            int c = rndInt(1, m.cols - 2);
            if (m.grid[r][c] == '.') {
                m.grid[r][c] = 'S';
                m.stations.push_back({r, c});
                break;
            }
        }
    }

    // clienti
    for (int i = 0; i < cfg.clientsCount; i++) {
        for (int t = 0; t < 800; t++) {
            int r = rndInt(1, m.rows - 2);
            int c = rndInt(1, m.cols - 2);
            if (m.grid[r][c] == '.') {
                m.grid[r][c] = 'D';
                m.destinations.push_back({r, c});
                break;
            }
        }
    }

    return m;
}

Map ProceduralMapGenerator::generate(const Config& cfg) {
    for (int k = 0; k < 200; k++) {
        Map m = generateOnce(cfg);
        if (validateConnectivity(m)) return m;
    }
    throw runtime_error("Nu pot genera harta valida dupa 200 incercari.");
}
