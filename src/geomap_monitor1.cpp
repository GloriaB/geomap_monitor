#include "geomap_monitor/geomap_monitor.hpp"

#include <curl/curl.h>

#include <sstream>
#include <iomanip>
#include <stdexcept>

using json = nlohmann::json;

namespace
{

size_t WriteCallback(void *contents,
                     size_t size,
                     size_t nmemb,
                     std::string *buffer)
{
    buffer->append(static_cast<char *>(contents), size * nmemb);
    return size * nmemb;
}

std::string httpGet(const std::string &url)
{
    CURL *curl = curl_easy_init();

    if (!curl)
        throw std::runtime_error("Unable to initialize CURL");

    std::string response;

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);

    CURLcode res = curl_easy_perform(curl);

    if (res != CURLE_OK)
    {
        std::string err = curl_easy_strerror(res);
        curl_easy_cleanup(curl);
        throw std::runtime_error("HTTP request failed: " + err);
    }

    curl_easy_cleanup(curl);

    return response;
}

} // namespace

////////////////////////////////////////////////////////////////////////////////
// Constructor
////////////////////////////////////////////////////////////////////////////////

GeoMapMonitor::GeoMapMonitor()
: Node("geomap_monitor"),
  initialized_(false)
{
    declare_parameter<std::string>("source_uri", "");
    declare_parameter<std::string>("notif_uri", "");
    declare_parameter<int>("polling_period", 5);

    get_parameter("source_uri", source_uri_);
    get_parameter("notif_uri", notif_uri_);

    int period;
    get_parameter("polling_period", period);

    timer_ = create_wall_timer(
        std::chrono::seconds(period),
        std::bind(&GeoMapMonitor::timerCallback, this));

    RCLCPP_INFO(get_logger(), "GeoMap Monitor started");
}

////////////////////////////////////////////////////////////////////////////////
// Check updates
////////////////////////////////////////////////////////////////////////////////

bool GeoMapMonitor::checkUpdate()
{
    auto body = httpGet(notif_uri_);

    json root = json::parse(body);

    if (!root.contains("last_update"))
        throw std::runtime_error("Missing field 'last_update'");

    std::string date = root["last_update"];

    std::tm tm = {};

    std::stringstream ss(date);

    ss >> std::get_time(&tm, "%Y-%m-%d %H:%M:%S");

    if (ss.fail())
        throw std::runtime_error("Cannot parse date: " + date);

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

////////////////////////////////////////////////////////////////////////////////
// Download GeoJSON
////////////////////////////////////////////////////////////////////////////////

void GeoMapMonitor::download()
{
    auto body = httpGet(source_uri_);

    json root = json::parse(body);

    //
    // TODO
    //
    // GeoJsonParser parser;
    // parser.setGeoJson(root);
    // collection_ = parser.parse();
    //

    RCLCPP_INFO(
        get_logger(),
        "GeoJSON downloaded successfully");
}

////////////////////////////////////////////////////////////////////////////////
// Timer callback
////////////////////////////////////////////////////////////////////////////////

void GeoMapMonitor::timerCallback()
{
    try
    {
        if (checkUpdate())
        {
            RCLCPP_INFO(
                get_logger(),
                "New GeoMap available");

            download();

            //
            // TODO
            // publish FeatureCollection
            //
        }
        else
        {
            RCLCPP_DEBUG(
                get_logger(),
                "GeoMap already up-to-date");
        }
    }
    catch (const std::exception &e)
    {
        RCLCPP_ERROR(
            get_logger(),
            "GeoMap error: %s",
            e.what());
    }
}