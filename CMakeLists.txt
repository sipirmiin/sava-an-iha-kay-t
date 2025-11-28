cmake_minimum_required(VERSION 3.8)
project(video_control_pkg)

# Derleme seçenekleri
if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# 1. Gerekli tüm ROS ve Harici Paket Bağımlılıklarını Bul
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(OpenCV REQUIRED) # OpenCV'yi bul ve kütüphanesini bağla

# OpenCV include dizinini ekle
include_directories(${OpenCV_INCLUDE_DIRS})

# 2. DÜĞÜM 1: video_recorder_control_node
add_executable(video_recorder_control_node src/video_recorder_control_node.cpp)
ament_target_dependencies(video_recorder_control_node
  rclcpp
  std_msgs
)

# 3. DÜĞÜM 2: video_writer_node
add_executable(video_writer_node src/video_writer_node.cpp)
ament_target_dependencies(video_writer_node
  rclcpp
  std_msgs
  sensor_msgs
  cv_bridge
)

# OpenCV kütüphanelerini bağla
target_link_libraries(video_writer_node ${OpenCV_LIBRARIES})

# 4. Kurulum Ayarları
install(TARGETS
  video_recorder_control_node
  video_writer_node
  DESTINATION lib/${PROJECT_NAME}
)

# 5. Dışa Aktarma
ament_export_dependencies(rclcpp std_msgs sensor_msgs cv_bridge)

ament_package()

