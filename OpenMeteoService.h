#ifndef OPENMETEOSERVICE_H
#define OPENMETEOSERVICE_H

#include <QNetworkAccessManager>
#include <QUrl>

#include <functional>
#include <string>

#include "weathercore.h"

// الخدمة الحقيقية: بتكلم Open-Meteo (مجاني ومش محتاج API key)
// الطلبات هنا كلها Asynchronous: بتبعت الطلب وترجع على طول،
// والنتيجة بتيجي في الكول باك عشان الواجهة متتجمدش
class OpenMeteoService : public WeatherService
{
public:
    OpenMeteoService() = default;

    // النسخة المتزامنة (Synchronous) - موجودة للاختبارات وللتوافق
    std::vector<Location> searchLocations(const std::string &cityName) override;
    CurrentWeather getCurrentWeather(const Location &location) override;
    std::vector<ForecastDay> getForecast(const Location &location, int days) override;
    std::vector<HourlyWeather> getHourly(const Location &location, int hours) override;

    // النسخة غير المتزامنة (Asynchronous) - هي اللي الـGUI بيستخدمها
    void searchLocationsAsync(const std::string &cityName,
                              LocationCallback onSuccess, ErrorCallback onError) override;
    void getCurrentWeatherAsync(const Location &location,
                                CurrentCallback onSuccess, ErrorCallback onError) override;
    void getForecastAsync(const Location &location, int days,
                          ForecastCallback onSuccess, ErrorCallback onError) override;
    void getHourlyAsync(const Location &location, int hours,
                        HourlyCallback onSuccess, ErrorCallback onError) override;

    void setTimeoutMs(int milliseconds) { m_timeoutMs = milliseconds; }
    int getTimeoutMs() const { return m_timeoutMs; }

private:
    using BodyCallback = std::function<void(const std::string &body)>;

    // بينفذ طلب واحد فعليًا: بينجح -> onBody، بيفشل -> onError
    void fetch(const QUrl &url, BodyCallback onBody, ErrorCallback onError);

    // غلاف متزامن حوالين fetch، مستخدم بس في النسخة الـSynchronous
    std::string get(const QUrl &url);

    QUrl buildUrl(const Location &location, int days) const;
    QUrl buildHourlyUrl(const Location &location) const;
    QUrl buildSearchUrl(const std::string &cityName) const;

    std::vector<Location> parseGeocodingJson(const std::string &json);
    CurrentWeather parseWeatherJson(const std::string &json);
    std::vector<ForecastDay> parseForecastJson(const std::string &json);
    std::vector<HourlyWeather> parseHourlyJson(const std::string &json);

    QNetworkAccessManager m_manager;
    int m_timeoutMs = 12000;
};

#endif // OPENMETEOSERVICE_H
