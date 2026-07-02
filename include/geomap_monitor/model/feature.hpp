#pragma once

#include <string>

#include <nlohmann/json.hpp>

#include "geometry.hpp"
#include "properties.hpp"

class Feature
{
public:

    std::string type;

    Geometry geometry;

    Properties properties;
};

inline void from_json(const nlohmann::json &j,
                      Feature &f)
{
    j.at("type").get_to(f.type);
    j.at("geometry").get_to(f.geometry);
    j.at("properties").get_to(f.properties);
}