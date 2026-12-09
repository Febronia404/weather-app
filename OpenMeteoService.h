#ifndef OPENMETEOSERVICE_H
#define OPENMETEOSERVICE_H

#include <QNetworkAccessManager>
#include <QUrl>

#include "weathercore.h"

// الخدمة الحقيقية: بتكلم Open-Meteo (مجاني ومش محتاج API key)
class OpenMeteoService : public WeatherService
{
public:
    OpenMeteoService() = default;

    std::vector<Location> searchLocations(const std::string &cityName) override;
    CurrentWeather getCurrentWeather(const Location &location) override;
    std::vector<ForecastDay> getForecast(const Location &location, int days) override;
    std::vector<HourlyWeather> getHourly(const Location &location, int hours) override;

private:
    std::string get(const QUrl &url);
    QUrl buildUrl(const Location &location, int days) const;
    QUrl buildHourlyUrl(const Location &location) const;
    std::vector<Location> parseGeocodingJson(const std::string &json);
    CurrentWeather parseWeatherJson(const std::string &json);
    std::vector<ForecastDay> parseForecastJson(const std::string &json);
    std::vector<HourlyWeather> parseHourlyJson(const std::string &json);

    QNetworkAccessManager m_manager;
};

#endif // OPENMETEOSERVICE_H
