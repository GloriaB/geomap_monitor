#pragma once

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "feature.hpp"

class FeatureCollection
{
public:

    std::string type;

    std::vector<Feature> features;
};

inline void from_json(const nlohmann::json &j,
                      FeatureCollection &fc)
{
    j.at("type").get_to(fc.type);
    j.at("features").get_to(fc.features);
}