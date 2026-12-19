cmake_minimum_required(VERSION 3.8)
project(banyu_description)

find_package(ament_cmake REQUIRED)

install(DIRECTORY launch meshes urdf worlds
  DESTINATION share/${PROJECT_NAME}
)

install(PROGRAMS scripts/sim_suction_manager.py
  DESTINATION lib/${PROJECT_NAME}
)

ament_package()
