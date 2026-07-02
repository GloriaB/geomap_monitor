#pragma once

#include <string>
#include <memory>
#include <chrono>

#include <rclcpp/rclcpp.hpp>

#include <nlohmann/json.hpp>

class FeatureCollection;

class GeoMapMonitor : public rclcpp::Node
{
public:

    GeoMapMonitor();

private:

    bool checkUpdate();

    void download();

    void timerCallback();

private:

    std::string source_uri_;
    std::string notif_uri_;

    std::shared_ptr<FeatureCollection> collection_;

    std::chrono::system_clock::time_point last_update_;

    bool initialized_;

    rclcpp::TimerBase::SharedPtr timer_;
};
