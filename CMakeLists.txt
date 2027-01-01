cmake_minimum_required(VERSION 3.15)
project(SmartHospitalFinal CXX)
set(CMAKE_CXX_STANDARD 17)
find_package(Threads REQUIRED)

add_executable(SmartHospital
    main.cpp
    common.cpp
    patientlist.cpp
    patients.cpp
    records.cpp
    mysemaphore.cpp
    doctors.cpp
    scheduling.cpp
    report.cpp
    race.cpp
    deadlock.cpp
    banker.cpp)
target_link_libraries(SmartHospital Threads::Threads)
