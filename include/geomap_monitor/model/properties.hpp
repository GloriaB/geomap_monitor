#pragma once

#include <string>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

class Properties
{
public:
    // campi generici (GeoJSON è dinamico)
    std::string id;
    std::string name;
};

inline void from_json(const json &j, Properties &p)
{
    // NON tutti i feature hanno properties complete
    if (j.contains("id"))
        p.id = j["id"].get<std::string>();

    if (j.contains("name"))
        p.name = j["name"].get<std::string>();
}