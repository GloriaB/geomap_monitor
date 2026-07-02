#include "geomap_monitor/geomap_monitor.hpp"

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);

    auto node = std::make_shared<GeoMapMonitor>();

    rclcpp::spin(node);

    rclcpp::shutdown();

    return 0;
}
