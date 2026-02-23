cmake_minimum_required(VERSION 3.13)
project(GetAdaptersAddressesCpp CXX)

add_executable(main main.cpp)

# Link Windows API libraries 
target_link_libraries(main PRIVATE ws2_32 iphlpapi)