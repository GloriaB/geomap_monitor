cmake_minimum_required(VERSION 3.8)
project(geomap_monitor)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# -----------------------------------------------------------------------------
# Dependencies
# -----------------------------------------------------------------------------

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)

find_package(CURL REQUIRED)
find_package(nlohmann_json REQUIRED)

# -----------------------------------------------------------------------------
# Include directories
# -----------------------------------------------------------------------------

include_directories(
  include
)

# -----------------------------------------------------------------------------
# Executable
# -----------------------------------------------------------------------------

add_executable(geomap_monitor

  src/main.cpp
  src/geomap_monitor.cpp
  src/geojson_parser.cpp

)

ament_target_dependencies(
  geomap_monitor
  rclcpp
)

target_link_libraries(
  geomap_monitor

  CURL::libcurl
  nlohmann_json::nlohmann_json

)

# -----------------------------------------------------------------------------
# Install
# -----------------------------------------------------------------------------

install(
  TARGETS geomap_monitor
  DESTINATION lib/${PROJECT_NAME}
)

install(
  DIRECTORY include/
  DESTINATION include/
)

install(
  DIRECTORY launch config
  DESTINATION share/${PROJECT_NAME}
  OPTIONAL
)

ament_package()
