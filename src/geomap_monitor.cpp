#include "geomap_monitor/geomap_monitor.hpp"
#include "geomap_monitor/geojson_parser.hpp"

#include <curl/curl.h>
#include <nlohmann/json.hpp>

#include <sstream>
#include <iomanip>
#include <stdexcept>

using json = nlohmann::json;

namespace
{

size_t WriteCallback(void *contents,
                     size_t size,
                     size_t nmemb,
                     void *userp)
{
    ((std::string *)userp)->append(
        static_cast<char *>(contents),
        size * nmemb);

    return size * nmemb;
}

std::string httpGet(const std::string &url)
{
    CURL *curl = curl_easy_init();

    if (!curl)
        throw std::runtime_error("Cannot initialize CURL");

    std::string response;

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

    CURLcode res = curl_easy_perform(curl);

    if (res != CURLE_OK)
    {
        std::string msg = curl_easy_strerror(res);
        curl_easy_cleanup(curl);
        throw std::runtime_error(msg);
    }

    long code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &code);

    curl_easy_cleanup(curl);

    if (code != 200)
    {
        throw std::runtime_error(
            "HTTP error code: " + std::to_string(code));
    }

    return response;
}

} // namespace

//////////////////////////////////////////////////////////////

GeoMapMonitor::GeoMapMonitor()
    : Node("geomap_monitor"),
      initialized_(false)
{
    declare_parameter("source_uri", "");
    declare_parameter("notif_uri", "");
    declare_parameter("polling_period", 5);

    source_uri_ = get_parameter("source_uri").as_string();
    notif_uri_ = get_parameter("notif_uri").as_string();

    int period = get_parameter("polling_period").as_int();

    RCLCPP_INFO(get_logger(), "Source URI : %s", source_uri_.c_str());
    RCLCPP_INFO(get_logger(), "Notify URI : %s", notif_uri_.c_str());
    RCLCPP_INFO(get_logger(), "Polling    : %d s", period);

    timer_ = create_wall_timer(
        std::chrono::seconds(period),
        std::bind(&GeoMapMonitor::timerCallback, this));

    RCLCPP_INFO(get_logger(), "GeoMap Monitor started");
}

//////////////////////////////////////////////////////////////
// CHECK UPDATE
//////////////////////////////////////////////////////////////

bool GeoMapMonitor::checkUpdate()
{
    RCLCPP_INFO(get_logger(), "Checking %s", notif_uri_.c_str());

    std::string body = httpGet(notif_uri_);

    json root;

    try
    {
        root = json::parse(body);
    }
    catch (const std::exception &e)
    {
        throw std::runtime_error(
            std::string("Invalid JSON: ") + e.what());
    }

    if (!root.contains("last_update"))
    {
        throw std::runtime_error("Missing field: last_update");
    }

    std::string date = root["last_update"].get<std::string>();

    std::tm tm = {};
    std::stringstream ss(date);

    ss >> std::get_time(&tm, "%Y-%m-%d %H:%M:%S");

    if (ss.fail())
    {
        throw std::runtime_error("Date parsing failed: " + date);
    }

    auto tp =
        std::chrono::system_clock::from_time_t(std::mktime(&tm));

    if (!initialized_)
    {
        initialized_ = true;
        last_update_ = tp;
        return true;
    }

    if (tp > last_update_)
    {
        last_update_ = tp;
        return true;
    }

    return false;
}

//////////////////////////////////////////////////////////////
// DOWNLOAD + PARSER
//////////////////////////////////////////////////////////////

void GeoMapMonitor::download()
{
    RCLCPP_INFO(get_logger(), "Downloading GeoJSON...");

    std::string body = httpGet(source_uri_);

    RCLCPP_INFO(get_logger(), "Downloaded %lu bytes", body.size());

    json geojson;

    try
    {
        geojson = json::parse(body);
    }
    catch (const std::exception &e)
    {
        throw std::runtime_error(
            std::string("GeoJSON parse error: ") + e.what());
    }

    try
    {
        GeoJsonParser parser;

        parser.setGeoJson(geojson);

        collection_ = std::make_shared<FeatureCollection>(
            parser.parse()
        );
    }
    catch (const std::exception &e)
    {
        throw std::runtime_error(
            std::string("GeoJSON conversion error: ") + e.what());
    }

    RCLCPP_INFO(
        get_logger(),
        "GeoJSON parsed successfully (%zu features)",
        collection_->features.size());
}

//////////////////////////////////////////////////////////////
// TIMER
//////////////////////////////////////////////////////////////

void GeoMapMonitor::timerCallback()
{
    try
    {
        if (checkUpdate())
        {
            RCLCPP_INFO(get_logger(), "Map updated");

            download();
        }
        else
        {
            RCLCPP_INFO(get_logger(), "No update available");
        }
    }
    catch (const std::exception &e)
    {
        RCLCPP_ERROR(get_logger(), "%s", e.what());
    }
}