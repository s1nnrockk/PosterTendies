cmake_minimum_required(VERSION 3.21)
project(PosterTendies VERSION 0.3.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Core)
qt_add_executable(PosterTendies
  src/main.cpp
  src/MainWindow.cpp
  src/MainWindow.h
  src/TendiesArchive.cpp
  src/TendiesArchive.h
)
target_link_libraries(PosterTendies PRIVATE Qt6::Widgets)

add_executable(PosterTendiesArchiveCheck
  src/archive_check.cpp
  src/TendiesArchive.cpp
  src/TendiesArchive.h
)
target_link_libraries(PosterTendiesArchiveCheck PRIVATE Qt6::Core)
if(WIN32)
  set_target_properties(PosterTendies PROPERTIES WIN32_EXECUTABLE TRUE)
endif()
