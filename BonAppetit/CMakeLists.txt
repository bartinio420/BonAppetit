# Alternativa para Visual Studio / CLion:
#   cmake -B build -DMYSQL_DIR="C:/Program Files/MySQL/MySQL Server 8.4"
#   cmake --build build --config Release
# El ejecutable queda en la carpeta del proyecto (necesita la carpeta web/ y libmysql.dll al lado).
cmake_minimum_required(VERSION 3.15)
project(BonAppetit CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(MYSQL_DIR "C:/Program Files/MySQL/MySQL Server 8.4" CACHE PATH "Carpeta de MySQL Server")
find_path(MYSQL_INCLUDE mysql.h HINTS "${MYSQL_DIR}/include" PATH_SUFFIXES mysql REQUIRED)
find_library(MYSQL_LIB NAMES libmysql mysql mysqlclient HINTS "${MYSQL_DIR}/lib" REQUIRED)

file(GLOB_RECURSE FUENTES CONFIGURE_DEPENDS src/*.cpp)`r`nlist(FILTER FUENTES EXCLUDE REGEX "src/api/")  # el servidor HTTP lo reemplazo PHP
add_executable(BonAppetit ${FUENTES})
target_include_directories(BonAppetit PRIVATE "${MYSQL_INCLUDE}")
target_link_libraries(BonAppetit PRIVATE "${MYSQL_LIB}")

if(MSVC)
    target_compile_options(BonAppetit PRIVATE /utf-8 /bigobj)
endif()
if(WIN32)
    target_compile_definitions(BonAppetit PRIVATE _WIN32_WINNT=0x0A00)
    target_link_libraries(BonAppetit PRIVATE ws2_32)
else()
    find_package(Threads REQUIRED)
    target_link_libraries(BonAppetit PRIVATE Threads::Threads)
endif()

set_target_properties(BonAppetit PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_SOURCE_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_SOURCE_DIR}")

