#include "mapGen.h"
#include <fstream>
#include <stdexcept>
#include <vector>

using namespace std;


// pentru partea de algoritmica: BFS pentru distante si next step
// ignoreWalls = true pentru drone si permite reutilizarea codului
// prin BFS facem si validarea hartii
Map loadMapFromFile(const string& filename, int rows, int cols) {
    ifstream fin(filename.c_str());
    if (!fin) throw runtime_error("Nu pot deschide " + filename);

    Map m;
    m.rows = rows;
    m.cols = cols;
    m.grid.clear();
    m.stations.clear();
    m.destinations.clear();
    m.base = {-1, -1};

    string line;
    for (int r = 0; r < rows; r++) {
        if (!getline(fin, line)) throw runtime_error("map.txt are prea putine linii");
        if ((int)line.size() < cols) throw runtime_error("map.txt linie prea scurta");

        line = line.substr(0, cols);
        m.grid.push_back(line);

        for (int c = 0; c < cols; c++) {
            if (m.grid[r][c] == 'B') m.base = {r, c};
            else if (m.grid[r][c] == 'S') m.stations.push_back({r, c});
            else if (m.grid[r][c] == 'D') m.destinations.push_back({r, c});
        }
    }

    if (m.base.r == -1) throw runtime_error("Harta nu are baza B.");
    if (m.destinations.empty()) throw runtime_error("Harta nu are niciun D.");

    return m;
}

bool validateConnectivity(const Map& m) {
    int N = m.rows * m.cols;
    vector<int> vis(N, 0);

    auto idx = [&](int r, int c) -> int { return r * m.cols + c; };

    vector<Pos> q;
    q.reserve(N);
    int head = 0;

    q.push_back(m.base);
    vis[idx(m.base.r, m.base.c)] = 1;

    int dr[4] = {-1, 1, 0, 0};
    int dc[4] = {0, 0, -1, 1};

    while (head < (int)q.size()) {
        Pos curr = q[head++];

        for (int k = 0; k < 4; k++) {
            int nr = curr.r + dr[k];
            int nc = curr.c + dc[k];
            if (!m.inBounds(nr, nc)) continue;
            if (!m.passable(nr, nc)) continue;

            int id = idx(nr, nc);
            if (vis[id]) continue;
            vis[id] = 1;
            q.push_back({nr, nc});
        }
    }

    for (auto p : m.stations) if (!vis[idx(p.r, p.c)]) return false;
    for (auto p : m.destinations) if (!vis[idx(p.r, p.c)]) return false;
    return true;
}

static inline bool passableForBfs(const Map& m, int r, int c, bool ignoreWalls) {
    if (!m.inBounds(r, c)) return false;
    if (ignoreWalls) return true;
    return m.passable(r, c);
}

int bfsDistance(const Map& m, Pos start, Pos goal) {
    return bfsDistance(m, start, goal, false);
}

int bfsDistance(const Map& m, Pos start, Pos goal, bool ignoreWalls) {
    if (start.r == goal.r && start.c == goal.c) return 0;

    int N = m.rows * m.cols;
    vector<int> dist(N, -1);

    auto idx = [&](int r, int c) -> int { return r * m.cols + c; };

    vector<Pos> q;
    q.reserve(N);
    int head = 0;

    dist[idx(start.r, start.c)] = 0;
    q.push_back(start);

    int dr[4] = {-1, 1, 0, 0};
    int dc[4] = {0, 0, -1, 1};

    while (head < (int)q.size()) {
        Pos cur = q[head++];
        int cd = dist[idx(cur.r, cur.c)];

        for (int k = 0; k < 4; k++) {
            int nr = cur.r + dr[k];
            int nc = cur.c + dc[k];
            if (!passableForBfs(m, nr, nc, ignoreWalls)) continue;

            int id = idx(nr, nc);
            if (dist[id] != -1) continue;

            dist[id] = cd + 1;
            if (nr == goal.r && nc == goal.c) return dist[id];

            q.push_back({nr, nc});
        }
    }
    return -1;
}

Pos bfsNextStep(const Map& m, Pos start, Pos goal) {
    return bfsNextStep(m, start, goal, false);
}

Pos bfsNextStep(const Map& m, Pos start, Pos goal, bool ignoreWalls) {
    if (start.r == goal.r && start.c == goal.c) return start;

    int N = m.rows * m.cols;
    vector<int> dist(N, -1);
    vector<int> parent(N, -1);

    auto idx = [&](int r, int c) -> int { return r * m.cols + c; };

    vector<Pos> q;
    q.reserve(N);
    int head = 0;

    int s = idx(start.r, start.c);
    int g = idx(goal.r, goal.c);

    dist[s] = 0;
    q.push_back(start);

    int dr[4] = {-1, 1, 0, 0};
    int dc[4] = {0, 0, -1, 1};

    while (head < (int)q.size()) {
        Pos cur = q[head++];
        int curId = idx(cur.r, cur.c);

        if (curId == g) break;

        for (int k = 0; k < 4; k++) {
            int nr = cur.r + dr[k];
            int nc = cur.c + dc[k];
            if (!passableForBfs(m, nr, nc, ignoreWalls)) continue;

            int nid = idx(nr, nc);
            if (dist[nid] != -1) continue;

            dist[nid] = dist[curId] + 1;
            parent[nid] = curId;
            q.push_back({nr, nc});
        }
    }

    if (parent[g] == -1) return start; // nu exista drum

    // mergem inapoi de la goal pana ajungem imediat dupa start
    int cur = g;
    while (parent[cur] != s && parent[cur] != -1) {
        cur = parent[cur];
    }
    if (parent[cur] == -1) return start;

    int r = cur / m.cols;
    int c = cur % m.cols;
    return {r, c};
}
