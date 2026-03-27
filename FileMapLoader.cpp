#include "FileMapLoader.h"
#include "mapGen.h"
#include <stdexcept>

using namespace std;

Map FileMapLoader::generate(const Config& cfg) {
    Map m = loadMapFromFile(filename, cfg.rows, cfg.cols);
    if (!validateConnectivity(m)) {
        throw runtime_error("Harta din fisier e invalida (BFS esuat).");
    }
    return m;
}
