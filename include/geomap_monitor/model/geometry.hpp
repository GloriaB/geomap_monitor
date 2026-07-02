#pragma once

#include <string>
#include <vector>
#include <variant>

#include <nlohmann/json.hpp>

using json = nlohmann::json;

//////////////////////////////////////////////////////////////
// Basic GeoJSON geometry types
//////////////////////////////////////////////////////////////

struct Point
{
    double x{0.0};
    double y{0.0};
};

inline void from_json(const json &j, Point &p)
{
    if (j.is_array() && j.size() >= 2)
    {
        p.x = j.at(0).get<double>();
        p.y = j.at(1).get<double>();
    }
}

//////////////////////////////////////////////////////////////

struct LineString
{
    std::vector<Point> points;
};

inline void from_json(const json &j, LineString &l)
{
    l.points = j.get<std::vector<Point>>();
}

//////////////////////////////////////////////////////////////

struct Polygon
{
    // GeoJSON Polygon = array of linear rings
    std::vector<std::vector<Point>> rings;
};

inline void from_json(const json &j, Polygon &p)
{
    p.rings = j.get<std::vector<std::vector<Point>>>();
}

//////////////////////////////////////////////////////////////
// Geometry wrapper (like Java inheritance)
//////////////////////////////////////////////////////////////

class Geometry
{
public:

    std::string type;

    std::variant<Point, LineString, Polygon> data;
};

inline void from_json(const json &j, Geometry &g)
{
    g.type = j.at("type").get<std::string>();

    const json &coords = j.at("coordinates");

    if (g.type == "Point")
    {
        g.data = coords.get<Point>();
    }
    else if (g.type == "LineString")
    {
        g.data = coords.get<LineString>();
    }
    else if (g.type == "Polygon")
    {
        g.data = coords.get<Polygon>();
    }
    else
    {
        throw std::runtime_error("Unsupported geometry type: " + g.type);
    }
}