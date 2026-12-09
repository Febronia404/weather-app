#include "OpenMeteoService.h"

#include <QEventLoop>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QUrlQuery>

#include <memory>
#include <utility>

// بنحول كود الطقس من Open-Meteo لكلام مفهوم
static std::string weatherCodeToText(int code)
{
    if (code == 0) return "Clear sky";
    if (code == 1) return "Mainly clear";
    if (code == 2) return "Partly cloudy";
    if (code == 3) return "Overcast";
    if (code == 45 || code == 48) return "Fog";
    if (code >= 51 && code <= 57) return "Drizzle";
    if (code >= 61 && code <= 67) return "Rain";
    if (code >= 71 && code <= 77) return "Snow";
    if (code >= 80 && code <= 82) return "Rain showers";
    if (code >= 85 && code <= 86) return "Snow showers";
    if (code >= 95) return "Thunderstorm";
    return "Unknown";
}

// ================== الطلب الأساسي ==================
// بيبعت الطلب ويرجع فورًا، والرد بييجي في الكول باك.
// فيه Timeout، ورسائل خطأ واضحة لكل نوع مشكلة.
void OpenMeteoService::fetch(const QUrl &url, BodyCallback onBody, ErrorCallback onError)
{
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, "WeatherApp/1.0");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);

    QNetworkReply *reply = m_manager.get(request);

    auto timedOut = std::make_shared<bool>(false);

    auto *timer = new QTimer(reply);
    timer->setSingleShot(true);
    QObject::connect(timer, &QTimer::timeout, reply, [reply, timedOut]() {
        *timedOut = true;
        reply->abort();
    });
    timer->start(m_timeoutMs);

    QObject::connect(reply, &QNetworkReply::finished, reply,
                     [reply, timedOut, onBody, onError]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            std::string message;
            ErrorType type = ErrorType::NETWORK;

            if (*timedOut) {
                message = "Connection timed out. Check your internet connection and try again.";
            } else if (reply->error() == QNetworkReply::HostNotFoundError
                       || reply->error() == QNetworkReply::UnknownNetworkError
                       || reply->error() == QNetworkReply::NetworkSessionFailedError) {
                message = "No internet connection. Check your network and try again.";
            } else if (reply->error() == QNetworkReply::ContentNotFoundError) {
                message = "Weather server could not find data for this place.";
                type = ErrorType::NOT_FOUND;
            } else if (reply->error() == QNetworkReply::TimeoutError) {
                message = "Connection timed out. Check your internet connection and try again.";
            } else {
                message = reply->errorString().toStdString();
            }

            if (onError) onError(message, type);
            return;
        }

        const std::string body = reply->readAll().toStdString();
        try {
            if (onBody) onBody(body);
        } catch (const WeatherException &e) {
            if (onError) onError(e.what(), e.getType());
        } catch (const std::exception &e) {
            if (onError) onError(e.what(), ErrorType::PARSE);
        }
    });
}

// غلاف متزامن: بيستخدم fetch وينتظر الرد.
// مستخدم بس في النسخة الـSynchronous (اختبارات / كود مش واجهة).
std::string OpenMeteoService::get(const QUrl &url)
{
    std::string body;
    bool finished = false;
    bool failed = false;
    std::string errorMessage;
    ErrorType errorType = ErrorType::NETWORK;

    QEventLoop loop;

    fetch(url,
          [&body, &finished, &loop](const std::string &result) {
              body = result;
              finished = true;
              loop.quit();
          },
          [&failed, &errorMessage, &errorType, &loop](std::string message, ErrorType type) {
              failed = true;
              errorMessage = std::move(message);
              errorType = type;
              loop.quit();
          });

    if (!finished && !failed)
        loop.exec();

    if (failed)
        throw WeatherException(errorMessage, errorType);
    return body;
}

// ================== النسخة غير المتزامنة ==================
void OpenMeteoService::searchLocationsAsync(const std::string &cityName,
                                            LocationCallback onSuccess, ErrorCallback onError)
{
    if (cityName.empty()) {
        if (onError) onError("City name is empty", ErrorType::INVALID_INPUT);
        return;
    }

    fetch(buildSearchUrl(cityName),
          [this, onSuccess](const std::string &body) {
              const std::vector<Location> places = parseGeocodingJson(body);
              if (onSuccess) onSuccess(places);
          },
          onError);
}

void OpenMeteoService::getCurrentWeatherAsync(const Location &location,
                                              CurrentCallback onSuccess, ErrorCallback onError)
{
    if (!location.isValid()) {
        if (onError) onError("Invalid location", ErrorType::INVALID_INPUT);
        return;
    }

    fetch(buildUrl(location, 1),
          [this, onSuccess](const std::string &body) {
              const CurrentWeather current = parseWeatherJson(body);
              if (onSuccess) onSuccess(current);
          },
          onError);
}

void OpenMeteoService::getForecastAsync(const Location &location, int days,
                                        ForecastCallback onSuccess, ErrorCallback onError)
{
    if (!location.isValid()) {
        if (onError) onError("Invalid location", ErrorType::INVALID_INPUT);
        return;
    }
    if (days < 1 || days > 16) {
        if (onError) onError("Days must be between 1 and 16", ErrorType::INVALID_INPUT);
        return;
    }

    fetch(buildUrl(location, days),
          [this, onSuccess](const std::string &body) {
              const std::vector<ForecastDay> forecast = parseForecastJson(body);
              if (onSuccess) onSuccess(forecast);
          },
          onError);
}

void OpenMeteoService::getHourlyAsync(const Location &location, int hours,
                                      HourlyCallback onSuccess, ErrorCallback onError)
{
    if (!location.isValid()) {
        if (onError) onError("Invalid location", ErrorType::INVALID_INPUT);
        return;
    }
    if (hours < 1 || hours > 24) {
        if (onError) onError("Hours must be between 1 and 24", ErrorType::INVALID_INPUT);
        return;
    }

    fetch(buildHourlyUrl(location),
          [this, onSuccess](const std::string &body) {
              const std::vector<HourlyWeather> hourly = parseHourlyJson(body);
              if (onSuccess) onSuccess(hourly);
          },
          onError);
}

// ================== النسخة المتزامنة ==================
std::vector<Location> OpenMeteoService::searchLocations(const std::string &cityName)
{
    if (cityName.empty())
        throw WeatherException("City name is empty", ErrorType::INVALID_INPUT);

    return parseGeocodingJson(get(buildSearchUrl(cityName)));
}

CurrentWeather OpenMeteoService::getCurrentWeather(const Location &location)
{
    if (!location.isValid())
        throw WeatherException("Invalid location", ErrorType::INVALID_INPUT);

    return parseWeatherJson(get(buildUrl(location, 1)));
}

std::vector<HourlyWeather> OpenMeteoService::getHourly(const Location &location, int hours)
{
    if (!location.isValid())
        throw WeatherException("Invalid location", ErrorType::INVALID_INPUT);
    if (hours < 1 || hours > 24)
        throw WeatherException("Hours must be between 1 and 24", ErrorType::INVALID_INPUT);

    return parseHourlyJson(get(buildHourlyUrl(location)));
}

std::vector<ForecastDay> OpenMeteoService::getForecast(const Location &location, int days)
{
    if (!location.isValid())
        throw WeatherException("Invalid location", ErrorType::INVALID_INPUT);
    if (days < 1 || days > 16)
        throw WeatherException("Days must be between 1 and 16", ErrorType::INVALID_INPUT);

    return parseForecastJson(get(buildUrl(location, days)));
}

// ================== بناء الروابط ==================
QUrl OpenMeteoService::buildSearchUrl(const std::string &cityName) const
{
    QUrl url("https://geocoding-api.open-meteo.com/v1/search");
    QUrlQuery query;
    query.addQueryItem("name", QString::fromStdString(cityName));
    query.addQueryItem("count", "10");
    query.addQueryItem("language", "en");
    query.addQueryItem("format", "json");
    url.setQuery(query);
    return url;
}

QUrl OpenMeteoService::buildHourlyUrl(const Location &location) const
{
    QUrl url("https://api.open-meteo.com/v1/forecast");
    QUrlQuery query;
    query.addQueryItem("latitude", QString::number(location.getLatitude()));
    query.addQueryItem("longitude", QString::number(location.getLongitude()));
    query.addQueryItem("hourly", "temperature_2m,weather_code");
    query.addQueryItem("timezone", "auto");
    query.addQueryItem("forecast_days", "2");
    url.setQuery(query);
    return url;
}

QUrl OpenMeteoService::buildUrl(const Location &location, int days) const
{
    QUrl url("https://api.open-meteo.com/v1/forecast");
    QUrlQuery query;
    query.addQueryItem("latitude", QString::number(location.getLatitude()));
    query.addQueryItem("longitude", QString::number(location.getLongitude()));
    query.addQueryItem("current",
                       "temperature_2m,relative_humidity_2m,apparent_temperature,"
                       "weather_code,wind_speed_10m");
    query.addQueryItem("daily", "weather_code,temperature_2m_max,temperature_2m_min");
    query.addQueryItem("timezone", "auto");
    query.addQueryItem("forecast_days", QString::number(days));
    url.setQuery(query);
    return url;
}

// ================== قراءة الردود ==================
std::vector<Location> OpenMeteoService::parseGeocodingJson(const std::string &json)
{
    const QJsonDocument doc = QJsonDocument::fromJson(QByteArray::fromStdString(json));
    if (!doc.isObject())
        throw WeatherException("Invalid server response", ErrorType::PARSE);

    const QJsonObject root = doc.object();
    if (!root.contains("results"))
        throw WeatherException("City not found. Please enter a valid city name.",
                               ErrorType::NOT_FOUND);

    std::vector<Location> places;
    for (const QJsonValue &value : root.value("results").toArray()) {
        const QJsonObject obj = value.toObject();
        const std::string name = obj.value("name").toString().toStdString();
        if (name.empty())
            continue;
        places.push_back(Location(name,
                                  obj.value("country").toString().toStdString(),
                                  obj.value("latitude").toDouble(),
                                  obj.value("longitude").toDouble()));
    }
    if (places.empty())
        throw WeatherException("City not found. Please enter a valid city name.",
                               ErrorType::NOT_FOUND);

    return places;
}

CurrentWeather OpenMeteoService::parseWeatherJson(const std::string &json)
{
    const QJsonDocument doc = QJsonDocument::fromJson(QByteArray::fromStdString(json));
    if (!doc.isObject())
        throw WeatherException("Invalid server response", ErrorType::PARSE);

    const QJsonObject current = doc.object().value("current").toObject();
    if (current.isEmpty())
        throw WeatherException("Missing weather data", ErrorType::PARSE);

    const int code = current.value("weather_code").toInt();
    return CurrentWeather(current.value("temperature_2m").toDouble(),
                          weatherCodeToText(code),
                          current.value("relative_humidity_2m").toInt(),
                          current.value("wind_speed_10m").toDouble(),
                          current.value("apparent_temperature").toDouble(),
                          code,
                          current.value("time").toString().toStdString());
}

std::vector<ForecastDay> OpenMeteoService::parseForecastJson(const std::string &json)
{
    const QJsonDocument doc = QJsonDocument::fromJson(QByteArray::fromStdString(json));
    if (!doc.isObject())
        throw WeatherException("Invalid server response", ErrorType::PARSE);

    const QJsonObject daily = doc.object().value("daily").toObject();
    const QJsonArray dates = daily.value("time").toArray();
    const QJsonArray maxTemps = daily.value("temperature_2m_max").toArray();
    const QJsonArray minTemps = daily.value("temperature_2m_min").toArray();
    const QJsonArray codes = daily.value("weather_code").toArray();

    if (dates.isEmpty() || dates.size() != maxTemps.size() || dates.size() != minTemps.size())
        throw WeatherException("Missing forecast data", ErrorType::PARSE);

    std::vector<ForecastDay> result;
    for (int i = 0; i < dates.size(); ++i) {
        const int code = codes.size() > i ? codes.at(i).toInt() : 0;
        result.push_back(ForecastDay(dates.at(i).toString().toStdString(),
                                     maxTemps.at(i).toDouble(),
                                     minTemps.at(i).toDouble(),
                                     weatherCodeToText(code),
                                     code));
    }
    return result;
}

std::vector<HourlyWeather> OpenMeteoService::parseHourlyJson(const std::string &json)
{
    const QJsonDocument doc = QJsonDocument::fromJson(QByteArray::fromStdString(json));
    if (!doc.isObject())
        throw WeatherException("Invalid server response", ErrorType::PARSE);

    const QJsonObject root = doc.object();

    // فرق توقيت المدينة عن UTC، جاي من Open-Meteo مع كل رد
    const int utcOffsetSeconds = root.value("utc_offset_seconds").toInt(0);

    const QJsonObject hourly = root.value("hourly").toObject();
    const QJsonArray times = hourly.value("time").toArray();
    const QJsonArray temps = hourly.value("temperature_2m").toArray();
    const QJsonArray codes = hourly.value("weather_code").toArray();

    if (times.isEmpty() || times.size() != temps.size())
        throw WeatherException("Missing hourly data", ErrorType::PARSE);

    std::vector<HourlyWeather> result;
    for (int i = 0; i < times.size(); ++i) {
        const int code = codes.size() > i ? codes.at(i).toInt() : 0;
        result.push_back(HourlyWeather(times.at(i).toString().toStdString(),
                                       temps.at(i).toDouble(),
                                       code,
                                       utcOffsetSeconds));
    }
    return result;
}
