#pragma once

#include <nlohmann/json.hpp>

#include "geomap_monitor/model/feature_collection.hpp"

class GeoJsonParser
{
public:

    GeoJsonParser() = default;

    void setGeoJson(const nlohmann::json &json);

    const nlohmann::json &getGeoJson() const;

    std::string getGeoJsonAsText() const;

    FeatureCollection parse() const;

private:

    nlohmann::json root_;
};