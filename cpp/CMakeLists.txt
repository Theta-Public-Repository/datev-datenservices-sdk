cmake_minimum_required(VERSION 3.16)
project(datev_sdk VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(DATEV_SDK_BUILD_SHARED "Build shared library" OFF)
option(DATEV_SDK_BUILD_TESTS "Build assert-based tests" ON)
option(DATEV_SDK_BUILD_EXAMPLES "Build connect sample" ON)

set(DATEV_SDK_SOURCES
  src/catalog.cpp
  src/models.cpp
  src/status.cpp
  src/pkce.cpp
  src/token_store.cpp
  src/http_client.cpp
  src/oauth_client.cpp
  src/services.cpp
  src/datev_c.cpp
)

if(DATEV_SDK_BUILD_SHARED)
  add_library(datev_sdk SHARED ${DATEV_SDK_SOURCES})
  target_compile_definitions(datev_sdk PRIVATE DATEV_SDK_EXPORTS PUBLIC DATEV_SDK_SHARED)
else()
  add_library(datev_sdk STATIC ${DATEV_SDK_SOURCES})
endif()

add_library(datev::sdk ALIAS datev_sdk)

target_include_directories(datev_sdk
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

if(WIN32)
  target_link_libraries(datev_sdk PUBLIC winhttp bcrypt)
  target_compile_definitions(datev_sdk PRIVATE UNICODE _UNICODE)
else()
  find_package(CURL REQUIRED)
  target_link_libraries(datev_sdk PUBLIC CURL::libcurl)
endif()

if(MSVC)
  target_compile_options(datev_sdk PRIVATE /W4 /permissive-)
else()
  target_compile_options(datev_sdk PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(DATEV_SDK_BUILD_TESTS)
  enable_testing()
  add_executable(datev_sdk_tests tests/test_core.cpp)
  target_link_libraries(datev_sdk_tests PRIVATE datev_sdk)
  add_test(NAME datev_sdk_tests COMMAND datev_sdk_tests)
endif()

if(DATEV_SDK_BUILD_EXAMPLES)
  add_executable(connect_sample examples/connect_sample.cpp)
  target_link_libraries(connect_sample PRIVATE datev_sdk)
endif()

install(TARGETS datev_sdk
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin)
install(DIRECTORY include/datev DESTINATION include)
