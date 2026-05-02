cmake_minimum_required(VERSION 3.16)
project(TomographySolver VERSION 1.0) # Match project name

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

# 1. Tell CMake where your header files are
include_directories(include)

# 2. Add your headers to the source list to ensure the IDE tracks them correctly
set(HEADERS
    include/TomographyEngine.h
    include/MainWindow.h
)

# 3. Add executable with all source and header files
add_executable(TomographySolver
    main.cpp
    src/TomographyEngine.cpp
    src/MainWindow.cpp
    ${HEADERS}
)

target_link_libraries(TomographySolver PRIVATE Qt6::Widgets)