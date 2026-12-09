#ifndef WEATHERCORE_H
#define WEATHERCORE_H

#include <functional>
#include <string>
#include <vector>
#include <stdexcept>

// انواع الاخطاء اللي ممكن تحصل في التطبيق
enum class ErrorType
{
    NETWORK,
    NOT_FOUND,
    PARSE,
    INVALID_INPUT
};

// استثناء خاص بينا، وارث من std::runtime_error
class WeatherException : public std::runtime_error
{
public:
    WeatherException(const std::string &message, ErrorType type)
        : std::runtime_error(message), m_type(type) {}

    ErrorType getType() const { return m_type; }

private:
    ErrorType m_type;
};

// ================= Location =================
class Location
{
public:
    Location() = default;
    Location(const std::string &cityName, const std::string &country,
             double latitude, double longitude)
        : m_cityName(cityName), m_country(country),
          m_latitude(latitude), m_longitude(longitude) {}

    std::string getCityName() const { return m_cityName; }
    std::string getCountry() const { return m_country; }
    double getLatitude() const { return m_latitude; }
    double getLongitude() const { return m_longitude; }
    bool isValid() const { return !m_cityName.empty(); }

    // الاسم اللي بيتعرض للمستخدم: المدينة وبجانبها البلد
    std::string getDisplayName() const
    {
        if (m_country.empty())
            return m_cityName;
        return m_cityName + ", " + m_country;
    }

private:
    std::string m_cityName;
    std::string m_country;
    double m_latitude = 0.0;
    double m_longitude = 0.0;
};

// ================= CurrentWeather =================
class CurrentWeather
{
public:
    CurrentWeather() = default;
    CurrentWeather(double temperature, const std::string &condition, int humidity,
                   double windSpeed, double feelsLike, int weatherCode,
                   const std::string &timestamp)
        : m_temperature(temperature), m_condition(condition), m_humidity(humidity),
          m_windSpeed(windSpeed), m_feelsLike(feelsLike),
          m_weatherCode(weatherCode), m_timestamp(timestamp) {}

    double getTemperature() const { return m_temperature; }
    std::string getCondition() const { return m_condition; }
    int getHumidity() const { return m_humidity; }
    double getWindSpeed() const { return m_windSpeed; }
    double getFeelsLike() const { return m_feelsLike; }
    int getWeatherCode() const { return m_weatherCode; }
    std::string getTimestamp() const { return m_timestamp; }

private:
    double m_temperature = 0.0;
    std::string m_condition;
    int m_humidity = 0;
    double m_windSpeed = 0.0;
    double m_feelsLike = 0.0;
    int m_weatherCode = 0;
    std::string m_timestamp;
};

// ================= ForecastDay =================
class ForecastDay
{
public:
    ForecastDay() = default;
    ForecastDay(const std::string &date, double maxTemp, double minTemp,
                const std::string &condition, int weatherCode)
        : m_date(date), m_maxTemp(maxTemp), m_minTemp(minTemp),
          m_condition(condition), m_weatherCode(weatherCode) {}

    std::string getDate() const { return m_date; }
    double getMaxTemp() const { return m_maxTemp; }
    double getMinTemp() const { return m_minTemp; }
    std::string getCondition() const { return m_condition; }
    int getWeatherCode() const { return m_weatherCode; }

private:
    std::string m_date;
    double m_maxTemp = 0.0;
    double m_minTemp = 0.0;
    std::string m_condition;
    int m_weatherCode = 0;
};

// ================= HourlyWeather =================
// m_utcOffsetSeconds: فرق توقيت المدينة عن UTC زي ما بيجي من Open-Meteo،
// عشان نعرف الساعة الحالية في المدينة نفسها مش في توقيت الجهاز
class HourlyWeather
{
public:
    HourlyWeather() = default;
    HourlyWeather(const std::string &time, double temperature, int weatherCode,
                  int utcOffsetSeconds = 0)
        : m_time(time), m_temperature(temperature), m_weatherCode(weatherCode),
          m_utcOffsetSeconds(utcOffsetSeconds) {}

    std::string getTime() const { return m_time; }
    double getTemperature() const { return m_temperature; }
    int getWeatherCode() const { return m_weatherCode; }
    int getUtcOffsetSeconds() const { return m_utcOffsetSeconds; }

    void setUtcOffsetSeconds(int seconds) { m_utcOffsetSeconds = seconds; }

private:
    std::string m_time;
    double m_temperature = 0.0;
    int m_weatherCode = 0;
    int m_utcOffsetSeconds = 0;
};

// ================= UnitConverter =================
class UnitConverter
{
public:
    static double celsiusToFahrenheit(double c) { return c * 9.0 / 5.0 + 32.0; }
    static double fahrenheitToCelsius(double f) { return (f - 32.0) * 5.0 / 9.0; }
    static double kmhToMph(double kmh) { return kmh * 0.621371; }
    static double mphToKmh(double mph) { return mph / 0.621371; }
};

// ================= WeatherService (abstract) =================
// الواجهة المجردة: فيها النسخة المتزامنة (Synchronous) والنسخة غير المتزامنة
// (Asynchronous). الـGUI بيستخدم الـAsync عشان الشاشة متتجمدش.
class WeatherService
{
public:
    using LocationCallback = std::function<void(std::vector<Location>)>;
    using CurrentCallback = std::function<void(CurrentWeather)>;
    using ForecastCallback = std::function<void(std::vector<ForecastDay>)>;
    using HourlyCallback = std::function<void(std::vector<HourlyWeather>)>;
    using ErrorCallback = std::function<void(std::string message, ErrorType type)>;

    virtual ~WeatherService() = default;

    virtual std::vector<Location> searchLocations(const std::string &cityName) = 0;
    virtual CurrentWeather getCurrentWeather(const Location &location) = 0;
    virtual std::vector<ForecastDay> getForecast(const Location &location, int days) = 0;
    virtual std::vector<HourlyWeather> getHourly(const Location &location, int hours) = 0;

    // التنفيذ الافتراضي: بينفذ النسخة المتزامنة ويرجّع النتيجة في الكول باك
    virtual void searchLocationsAsync(const std::string &cityName,
                                      LocationCallback onSuccess, ErrorCallback onError)
    {
        try {
            const std::vector<Location> places = searchLocations(cityName);
            if (onSuccess) onSuccess(places);
        } catch (const WeatherException &e) {
            if (onError) onError(e.what(), e.getType());
        } catch (const std::exception &e) {
            if (onError) onError(e.what(), ErrorType::NETWORK);
        }
    }

    virtual void getCurrentWeatherAsync(const Location &location,
                                        CurrentCallback onSuccess, ErrorCallback onError)
    {
        try {
            const CurrentWeather current = getCurrentWeather(location);
            if (onSuccess) onSuccess(current);
        } catch (const WeatherException &e) {
            if (onError) onError(e.what(), e.getType());
        } catch (const std::exception &e) {
            if (onError) onError(e.what(), ErrorType::NETWORK);
        }
    }

    virtual void getForecastAsync(const Location &location, int days,
                                  ForecastCallback onSuccess, ErrorCallback onError)
    {
        try {
            const std::vector<ForecastDay> forecast = getForecast(location, days);
            if (onSuccess) onSuccess(forecast);
        } catch (const WeatherException &e) {
            if (onError) onError(e.what(), e.getType());
        } catch (const std::exception &e) {
            if (onError) onError(e.what(), ErrorType::NETWORK);
        }
    }

    virtual void getHourlyAsync(const Location &location, int hours,
                                HourlyCallback onSuccess, ErrorCallback onError)
    {
        try {
            const std::vector<HourlyWeather> hourly = getHourly(location, hours);
            if (onSuccess) onSuccess(hourly);
        } catch (const WeatherException &e) {
            if (onError) onError(e.what(), e.getType());
        } catch (const std::exception &e) {
            if (onError) onError(e.what(), ErrorType::NETWORK);
        }
    }
};

#endif // WEATHERCORE_H
