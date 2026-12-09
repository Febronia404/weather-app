#include "OpenMeteoService.h"

#include <QEventLoop>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QUrlQuery>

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

// بيروح للرابط، يستنى الرد، ويرجع النص اللي رجع
std::string OpenMeteoService::get(const QUrl &url)
{
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, "WeatherApp/1.0");

    QNetworkReply *reply = m_manager.get(request);

    QEventLoop loop;
    QTimer timer;
    timer.setSingleShot(true);
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QObject::connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);
    timer.start(10000);   // 10 ثواني ولو مردش بنلغي
    loop.exec();

    if (!reply->isFinished()) {
        reply->abort();
        reply->deleteLater();
        throw WeatherException("Connection timed out", ErrorType::NETWORK);
    }

    if (reply->error() != QNetworkReply::NoError) {
        const std::string message = reply->errorString().toStdString();
        reply->deleteLater();
        throw WeatherException(message, ErrorType::NETWORK);
    }

    const std::string body = reply->readAll().toStdString();
    reply->deleteLater();
    return body;
}

std::vector<Location> OpenMeteoService::searchLocations(const std::string &cityName)
{
    if (cityName.empty())
        throw WeatherException("City name is empty", ErrorType::INVALID_INPUT);

    QUrl url("https://geocoding-api.open-meteo.com/v1/search");
    QUrlQuery query;
    query.addQueryItem("name", QString::fromStdString(cityName));
    query.addQueryItem("count", "5");
    query.addQueryItem("language", "en");
    query.addQueryItem("format", "json");
    url.setQuery(query);

    return parseGeocodingJson(get(url));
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

std::vector<Location> OpenMeteoService::parseGeocodingJson(const std::string &json)
{
    const QJsonDocument doc = QJsonDocument::fromJson(QByteArray::fromStdString(json));
    if (!doc.isObject())
        throw WeatherException("Invalid server response", ErrorType::PARSE);

    const QJsonObject root = doc.object();
    if (!root.contains("results"))
        throw WeatherException("City not found", ErrorType::NOT_FOUND);

    std::vector<Location> places;
    for (const QJsonValue &value : root.value("results").toArray()) {
        const QJsonObject obj = value.toObject();
        places.push_back(Location(obj.value("name").toString().toStdString(),
                                  obj.value("country").toString().toStdString(),
                                  obj.value("latitude").toDouble(),
                                  obj.value("longitude").toDouble()));
    }
    if (places.empty())
        throw WeatherException("City not found", ErrorType::NOT_FOUND);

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

    const QJsonObject hourly = doc.object().value("hourly").toObject();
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
                                       code));
    }
    return result;
}
