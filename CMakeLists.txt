cmake_minimum_required(VERSION 3.8)
project(litrobotics_control)

# Default to C++14
if(NOT CMAKE_CXX_STANDARD)
    set(CMAKE_CXX_STANDARD 14)
endif()

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_compile_options(-w)
endif()

if("$ENV{ROS_DISTRO}" STREQUAL "humble")
  add_compile_definitions(ROS_HUMBLE)
endif()


# find dependencies
find_package(ament_cmake REQUIRED)
find_package(ament_cmake_python REQUIRED)
find_package(hardware_interface REQUIRED)
find_package(pluginlib REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclpy REQUIRED)
find_package(urdf REQUIRED)
find_package(urdf_parser_plugin REQUIRED)
find_package(urdfdom REQUIRED)
find_package(urdfdom_headers REQUIRED)



find_package(litrobotics_msgs REQUIRED)

find_package(PkgConfig)
pkg_check_modules(SERIAL libserial)


add_library(${PROJECT_NAME} SHARED src/litrobotics_hw_interface.cpp)

target_include_directories(${PROJECT_NAME} PRIVATE include ${serial_INCLUDE_DIRS} ${rclcpp_INCLUDE_DIRS})

ament_target_dependencies(${PROJECT_NAME} hardware_interface pluginlib rclcpp urdf urdf_parser_plugin urdfdom urdfdom_headers litrobotics_msgs)
target_link_libraries(${PROJECT_NAME} ${SERIAL_LIBRARIES})

pluginlib_export_plugin_description_file(hardware_interface ${PROJECT_NAME}.xml)

ament_python_install_package(${PROJECT_NAME})
# Install Python executables
install(PROGRAMS
  scripts/synrpc_python_srv.py
  scripts/calibration.py
  scripts/test_srv.py
  DESTINATION lib/${PROJECT_NAME}
)

install(TARGETS ${PROJECT_NAME} DESTINATION lib)
install(DIRECTORY include DESTINATION include)
install(DIRECTORY
  config description
  DESTINATION share/${PROJECT_NAME}/
)

ament_export_include_directories(include)
ament_export_libraries(${PROJECT_NAME})
ament_export_dependencies(
  hardware_interface
  pluginlib
  rclcpp
  litrobotics_msgs
  urdf
  urdf_parser_plugin
  urdfdom
  urdfdom_headers
  ${SERIAL_LIBRARIES}
)

ament_package()