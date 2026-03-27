#pragma once
#include "IMapGenerator.h"

// generare procedurala a hartilor + validare BFS
class ProceduralMapGenerator : public IMapGenerator {
public:
    Map generate(const Config& cfg) override;

private:
    Map generateOnce(const Config& cfg);
};
