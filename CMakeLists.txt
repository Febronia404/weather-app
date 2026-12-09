cmake_minimum_required(VERSION 3.16)

project(WeatherApp VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Network)

qt_standard_project_setup()

qt_add_executable(WeatherApp
    main.cpp
    weathercore.h
    MockWeatherService.h
    OpenMeteoService.h
    OpenMeteoService.cpp
    WeatherGUI.h
    WeatherGUI.cpp
)

target_link_libraries(WeatherApp PRIVATE Qt6::Widgets Qt6::Network)

set_target_properties(WeatherApp PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)

# برنامج الاختبار (اختياري): cmake .. -DWEATHERAPP_BUILD_TESTS=ON
option(WEATHERAPP_BUILD_TESTS "Build the Weather App test program" OFF)

if(WEATHERAPP_BUILD_TESTS)
    qt_add_executable(WeatherAppTests
        tests/test_weatherapp.cpp
        weathercore.h
        MockWeatherService.h
        OpenMeteoService.h
        OpenMeteoService.cpp
        WeatherGUI.h
        WeatherGUI.cpp
    )
    target_link_libraries(WeatherAppTests PRIVATE Qt6::Widgets Qt6::Network)
endif()
