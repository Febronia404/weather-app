#ifndef MOCKWEATHERSERVICE_H
#define MOCKWEATHERSERVICE_H

#include "weathercore.h"

// خدمة وهمية بترجع بيانات ثابتة، بنستخدمها للتجربة من غير انترنت
class MockWeatherService : public WeatherService
{
public:
    std::vector<Location> searchLocations(const std::string &cityName) override
    {
        std::vector<Location> result;
        for (const Location &loc : m_mockLocations) {
            if (loc.getCityName() == cityName)
                result.push_back(loc);
        }
        if (result.empty())
            throw WeatherException("City not found: " + cityName, ErrorType::NOT_FOUND);
        return result;
    }

    CurrentWeather getCurrentWeather(const Location &location) override
    {
        if (!location.isValid())
            throw WeatherException("Invalid location", ErrorType::INVALID_INPUT);
        return CurrentWeather(24.5, "Partly cloudy", 55, 12.0, 26.0, 2, "2026-12-09T23:00");
    }

    std::vector<ForecastDay> getForecast(const Location &location, int days) override
    {
        if (days < 1 || days > 16)
            throw WeatherException("Days must be between 1 and 16", ErrorType::INVALID_INPUT);

        std::vector<ForecastDay> result;
        for (int i = 0; i < days; ++i) {
            result.push_back(ForecastDay("2026-12-" + std::to_string(10 + i),
                                         25.0 + i, 14.0 + i, "Clear sky", 0));
        }
        return result;
    }

    std::vector<HourlyWeather> getHourly(const Location &location, int hours) override
    {
        if (hours < 1 || hours > 24)
            throw WeatherException("Hours must be between 1 and 24", ErrorType::INVALID_INPUT);

        std::vector<HourlyWeather> result;
        for (int i = 0; i < hours; ++i) {
            const std::string hour = std::string(i < 10 ? "0" : "") + std::to_string(i);
            result.push_back(HourlyWeather(std::string("2026-12-10T") + hour + ":00", 18.0 + i, 1));
        }
        return result;
    }

private:
    std::vector<Location> m_mockLocations = {
        Location("Cairo", "Egypt", 30.0444, 31.2357),
        Location("Alexandria", "Egypt", 31.2001, 29.9187)
    };
};

#endif // MOCKWEATHERSERVICE_H
