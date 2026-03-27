#pragma once
#include "map.h"
#include "config.h"

// design pattern strategy pentru generarea hartilor  
class IMapGenerator {
public:
    virtual ~IMapGenerator() {}
    virtual Map generate(const Config& cfg) = 0;
};
