#include "geomap_monitor/geojson_parser.hpp"

#include <stdexcept>

using json = nlohmann::json;

void GeoJsonParser::setGeoJson(const json &json)
{
    root_ = json;
}

const json &GeoJsonParser::getGeoJson() const
{
    return root_;
}

std::string GeoJsonParser::getGeoJsonAsText() const
{
    return root_.dump(4);
}

FeatureCollection GeoJsonParser::parse() const
{
    if (root_.is_null())
    {
        throw std::runtime_error("GeoJSON is empty.");
    }

    try
    {
        return root_.get<FeatureCollection>();
    }
    catch (const std::exception &e)
    {
        throw std::runtime_error(
            std::string("Error parsing GeoJSON: ") + e.what());
    }
}
