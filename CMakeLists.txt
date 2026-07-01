


# A recipe that describes how to execute the logic program (C++ external depencency libraries)


# Declares the minimum version of CMake
cmake_minimum_required(VERSION 3.14)
# Declares the name of the project 
project(image_resize_server VERSION 1.0.0)

# Use C++17 modern C++ as the task requires (assign a value to a variable)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

#  Find required packages and failed to build if is not found
find_package(OpenCV REQUIRED)
find_package(Boost COMPONENTS context fiber date_time url REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(Threads REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(libasyik REQUIRED)

# Define the executable program based on the main.cpp
add_executable(${PROJECT_NAME} src/main.cpp)

# Include directories to tell the compiler where to look when found #include in main code
target_include_directories(${PROJECT_NAME} PRIVATE
    ${OpenCV_INCLUDE_DIRS}
    ${Boost_INCLUDE_DIRS}
    include/   # (base64.hpp lives here)
)

# Link all libraries from the main program to the actual compiled library
# Use what the library actually exposed
target_link_libraries(${PROJECT_NAME}
    ${OpenCV_LIBS}
    Boost::fiber
    Boost::context
    Boost::date_time
    Boost::url
    OpenSSL::SSL
    Threads::Threads
    nlohmann_json::nlohmann_json
    libasyik
)