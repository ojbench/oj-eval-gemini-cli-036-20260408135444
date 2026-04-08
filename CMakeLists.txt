cmake_minimum_required(VERSION 3.10)
project(dynamic_bitset)

set(CMAKE_CXX_STANDARD 17)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/main.cpp")
    add_executable(code main.cpp)
else()
    # Create a dummy executable if main.cpp doesn't exist
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/dummy.cpp" "int main() { return 0; }")
    add_executable(code "${CMAKE_CURRENT_BINARY_DIR}/dummy.cpp")
endif()
