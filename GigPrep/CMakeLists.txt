cmake_minimum_required(VERSION 3.16)
project(GigPrep CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows subsystem (no console window)
if(MSVC)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} /SUBSYSTEM:WINDOWS")
endif()

include_directories(third_party)

add_executable(GigPrep WIN32
    src/main.cpp
    src/storage/GigStore.cpp
    src/ui/MainWindow.cpp
    src/ui/GigDialog.cpp
    src/ui/TaskDialog.cpp
    src/alerts/AlertManager.cpp
)

target_link_libraries(GigPrep comctl32 shell32)
