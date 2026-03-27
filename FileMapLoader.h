#pragma once
#include "IMapGenerator.h"
#include <string>

using namespace std;

// incarcare harta din fisier
class FileMapLoader : public IMapGenerator {
    string filename;
public:
    explicit FileMapLoader(const string& f) : filename(f) {}
    Map generate(const Config& cfg) override;
};
