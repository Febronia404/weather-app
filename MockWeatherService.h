#ifndef MOCKWEATHERSERVICE_H
#define MOCKWEATHERSERVICE_H

#include <algorithm>
#include <cctype>

#include "weathercore.h"

// خدمة وهمية بترجع بيانات ثابتة، بنستخدمها للتجربة من غير انترنت.
// نفس التصميم اللي في الـUML: الـ data كلها في attributes واضحة
class MockWeatherService : public WeatherService
{
public:
    std::vector<Location> searchLocations(const std::string &cityName) override
    {
        if (cityName.empty())
            throw WeatherException("City name is empty", ErrorType::INVALID_INPUT);

        const std::string wanted = toLower(cityName);
        std::vector<Location> result;
        for (const Location &loc : mockLocations) {
            if (toLower(loc.getCityName()).find(wanted) != std::string::npos)
                result.push_back(loc);
        }
        if (result.empty())
            throw WeatherException("City not found. Please enter a valid city name.",
                                   ErrorType::NOT_FOUND);
        return result;
    }

    CurrentWeather getCurrentWeather(const Location &location) override
    {
        if (!location.isValid())
            throw WeatherException("Invalid location", ErrorType::INVALID_INPUT);

        return mockCurrentWeather;
    }

    std::vector<ForecastDay> getForecast(const Location &location, int days) override
    {
        if (!location.isValid())
            throw WeatherException("Invalid location", ErrorType::INVALID_INPUT);
        if (days < 1 || days > 16)
            throw WeatherException("Days must be between 1 and 16", ErrorType::INVALID_INPUT);

        std::vector<ForecastDay> result;
        for (int i = 0; i < days && i < int(mockForecast.size()); ++i)
            result.push_back(mockForecast[size_t(i)]);
        return result;
    }

    std::vector<HourlyWeather> getHourly(const Location &location, int hours) override
    {
        if (!location.isValid())
            throw WeatherException("Invalid location", ErrorType::INVALID_INPUT);
        if (hours < 1 || hours > 24)
            throw WeatherException("Hours must be between 1 and 24", ErrorType::INVALID_INPUT);

        std::vector<HourlyWeather> result;
        for (int i = 0; i < hours && i < int(mockHourly.size()); ++i)
            result.push_back(mockHourly[size_t(i)]);
        return result;
    }

private:
    static std::string toLower(const std::string &text)
    {
        std::string out = text;
        std::transform(out.begin(), out.end(), out.begin(),
                       [](unsigned char c) { return char(std::tolower(c)); });
        return out;
    }

    // كل البيانات الوهمية في مكان واحد
    std::vector<Location> mockLocations = {
        Location("Cairo", "Egypt", 30.0444, 31.2357),
        Location("Cairo", "United States", 37.0053, -89.1765),
        Location("Alexandria", "Egypt", 31.2001, 29.9187),
        Location("Kafr El Sheikh", "Egypt", 31.1107, 30.9388)
    };

    CurrentWeather mockCurrentWeather = CurrentWeather(24.5, "Partly cloudy", 55, 12.0,
                                                       26.0, 2, "2026-12-09T23:00");

    std::vector<ForecastDay> mockForecast = {
        ForecastDay("2026-12-10", 25.0, 14.0, "Clear sky", 0),
        ForecastDay("2026-12-11", 26.0, 15.0, "Mainly clear", 1),
        ForecastDay("2026-12-12", 27.0, 16.0, "Partly cloudy", 2),
        ForecastDay("2026-12-13", 26.0, 15.0, "Overcast", 3),
        ForecastDay("2026-12-14", 24.0, 13.0, "Rain", 61)
    };

    std::vector<HourlyWeather> mockHourly = {
        HourlyWeather("2026-12-10T00:00", 18.0, 1, 7200),
        HourlyWeather("2026-12-10T01:00", 17.5, 1, 7200),
        HourlyWeather("2026-12-10T02:00", 17.0, 2, 7200),
        HourlyWeather("2026-12-10T03:00", 16.5, 2, 7200),
        HourlyWeather("2026-12-10T04:00", 16.0, 3, 7200),
        HourlyWeather("2026-12-10T05:00", 16.0, 3, 7200),
        HourlyWeather("2026-12-10T06:00", 17.0, 2, 7200),
        HourlyWeather("2026-12-10T07:00", 18.5, 1, 7200),
        HourlyWeather("2026-12-10T08:00", 20.0, 0, 7200),
        HourlyWeather("2026-12-10T09:00", 22.0, 0, 7200),
        HourlyWeather("2026-12-10T10:00", 24.0, 0, 7200),
        HourlyWeather("2026-12-10T11:00", 25.5, 1, 7200)
    };

    std::string mockTimestamp = "2026-12-10T00:00";
};

#endif // MOCKWEATHERSERVICE_H
