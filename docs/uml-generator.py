# -*- coding: utf-8 -*-
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, FancyArrowPatch

W, H = 22.0, 13.6          # inches, landscape
FS_TITLE, FS_MEM, FS_EDGE = 11.5, 8.4, 8.4
CH = 0.0072                # inch per char per pt
LINE_H = 0.145             # inches per member line at FS_MEM

fig = plt.figure(figsize=(W, H), dpi=150)
ax = fig.add_axes([0, 0, 1, 1]); ax.set_xlim(0, W); ax.set_ylim(0, H); ax.axis("off")
ax.add_patch(plt.Rectangle((0, 0), W, H, color="white"))

boxes = {}

def box(key, title, stereo, attrs, methods, x, y_top, width):
    n = len(attrs) + len(methods) + (1 if stereo else 0)
    h = 0.30 + 0.16 * (1 if stereo else 0) + n * LINE_H + 0.34
    y = y_top - h
    ax.add_patch(FancyBboxPatch((x, y), width, h, boxstyle="round,pad=0,rounding_size=0.06",
                                linewidth=1.1, edgecolor="#33507f", facecolor="#f7faff", zorder=2))
    ax.add_patch(plt.Rectangle((x, y_top - 0.30), width, 0.30, facecolor="#dbe7ff",
                               edgecolor="#33507f", linewidth=1.1, zorder=3))
    ax.text(x + width / 2, y_top - 0.155, title, ha="center", va="center",
            fontsize=FS_TITLE, fontweight="bold", color="#10203a", zorder=4)
    yy = y_top - 0.36
    if stereo:
        ax.text(x + width / 2, yy - 0.08, stereo, ha="center", va="top", fontsize=8.6,
                style="italic", color="#4a5f85", zorder=4)
        yy -= 0.16
    ax.plot([x, x + width], [yy, yy], color="#33507f", linewidth=0.8, zorder=3)
    yy -= 0.06
    for a in attrs:
        ax.text(x + 0.09, yy, a, ha="left", va="top", fontsize=FS_MEM, color="#20304f",
                family="DejaVu Sans", zorder=4)
        yy -= LINE_H
    yy += 0.02
    ax.plot([x, x + width], [yy, yy], color="#33507f", linewidth=0.8, zorder=3)
    yy -= 0.06
    for m in methods:
        ax.text(x + 0.09, yy, m, ha="left", va="top", fontsize=FS_MEM, color="#20304f",
                family="DejaVu Sans", zorder=4)
        yy -= LINE_H
    boxes[key] = (x, y, width, h)
    return y

def link(a, b, style="solid", label="", ls="-", arrow="-|>", anchor_a="right", anchor_b="left"):
    ax_, ay_, aw_, ah_ = boxes[a]
    bx_, by_, bw_, bh_ = boxes[b]
    def pt(x, y, w, h, side):
        return {"right": (x + w, y + h / 2), "left": (x, y + h / 2),
                "top": (x + w / 2, y + h), "bottom": (x + w / 2, y)}[side]
    p1 = pt(ax_, ay_, aw_, ah_, anchor_a); p2 = pt(bx_, by_, bw_, bh_, anchor_b)
    ax.add_patch(FancyArrowPatch(p1, p2, arrowstyle=arrow, mutation_scale=13,
                                 linewidth=1.1, linestyle=ls, color="#33507f",
                                 shrinkA=1, shrinkB=1, zorder=1))
    if label:
        mx, my = (p1[0] + p2[0]) / 2, (p1[1] + p2[1]) / 2
        ax.text(mx, my + 0.07, label, ha="center", va="bottom", fontsize=FS_EDGE,
                color="#33507f", zorder=5,
                bbox=dict(boxstyle="round,pad=0.15", fc="white", ec="none"))

# ---------- column 1 : model ----------
x1, w1 = 0.35, 4.55
y = 13.2
box("Location", "Location", "", [
    "- m_cityName : string", "- m_country : string",
    "- m_latitude : double", "- m_longitude : double"], [
    "+ Location()", "+ Location(cityName, country, latitude, longitude)",
    "+ getCityName() : string", "+ getCountry() : string",
    "+ getLatitude() : double", "+ getLongitude() : double",
    "+ isValid() : bool", "+ getDisplayName() : string"], x1, y, w1)
y = boxes["Location"][1] - 0.28
box("CurrentWeather", "CurrentWeather", "", [
    "- m_temperature : double", "- m_condition : string", "- m_humidity : int",
    "- m_windSpeed : double", "- m_feelsLike : double",
    "- m_weatherCode : int", "- m_timestamp : string"], [
    "+ CurrentWeather()",
    "+ CurrentWeather(temperature, condition, humidity,",
    "                 windSpeed, feelsLike, weatherCode, timestamp)",
    "+ getTemperature() : double", "+ getCondition() : string",
    "+ getHumidity() : int", "+ getWindSpeed() : double",
    "+ getFeelsLike() : double", "+ getWeatherCode() : int",
    "+ getTimestamp() : string"], x1, y, w1)
y = boxes["CurrentWeather"][1] - 0.28
box("ForecastDay", "ForecastDay", "", [
    "- m_date : string", "- m_maxTemp : double", "- m_minTemp : double",
    "- m_condition : string", "- m_weatherCode : int"], [
    "+ ForecastDay()", "+ ForecastDay(date, maxTemp, minTemp, condition, weatherCode)",
    "+ getDate() : string", "+ getMaxTemp() : double", "+ getMinTemp() : double",
    "+ getCondition() : string", "+ getWeatherCode() : int"], x1, y, w1)
y = boxes["ForecastDay"][1] - 0.28
box("HourlyWeather", "HourlyWeather", "", [
    "- m_time : string", "- m_temperature : double", "- m_weatherCode : int",
    "- m_utcOffsetSeconds : int"], [
    "+ HourlyWeather()", "+ HourlyWeather(time, temperature, weatherCode, utcOffsetSeconds = 0)",
    "+ getTime() : string", "+ getTemperature() : double",
    "+ getWeatherCode() : int", "+ getUtcOffsetSeconds() : int",
    "+ setUtcOffsetSeconds(seconds : int) : void"], x1, y, w1)
y = boxes["HourlyWeather"][1] - 0.28
box("UnitConverter", "UnitConverter", "«static utility»", [], [
    "+ {static} celsiusToFahrenheit(c : double) : double",
    "+ {static} fahrenheitToCelsius(f : double) : double",
    "+ {static} kmhToMph(kmh : double) : double",
    "+ {static} mphToKmh(mph : double) : double"], x1, y, w1)

# ---------- column 2 : service contract ----------
x2, w2 = 5.25, 5.05
box("WeatherService", "WeatherService", "«abstract»", [
    "+ {typedef} LocationCallback, CurrentCallback, ForecastCallback,",
    "            HourlyCallback, ErrorCallback"], [
    "+ {virtual} ~WeatherService()",
    "+ {pure virtual} searchLocations(cityName : string)",
    "                     : vector<Location>",
    "+ {pure virtual} getCurrentWeather(location : Location)",
    "                     : CurrentWeather",
    "+ {pure virtual} getForecast(location : Location, days : int)",
    "                     : vector<ForecastDay>",
    "+ {pure virtual} getHourly(location : Location, hours : int)",
    "                     : vector<HourlyWeather>",
    "+ {virtual} searchLocationsAsync(cityName, onSuccess, onError) : void",
    "+ {virtual} getCurrentWeatherAsync(location, onSuccess, onError) : void",
    "+ {virtual} getForecastAsync(location, days, onSuccess, onError) : void",
    "+ {virtual} getHourlyAsync(location, hours, onSuccess, onError) : void"], x2, 13.2, w2)
y = boxes["WeatherService"][1] - 0.30
box("ErrorType", "ErrorType", "«enumeration»", ["NETWORK, NOT_FOUND, PARSE, INVALID_INPUT"], [], x2, y, w2)
y = boxes["ErrorType"][1] - 0.26
box("WeatherException", "WeatherException", "«extends std::runtime_error»",
    ["- m_type : ErrorType"],
    ["+ WeatherException(message : string, type : ErrorType)",
     "+ getType() : ErrorType"], x2, y, w2)

# ---------- column 3 : implementations ----------
x3, w3 = 10.7, 5.15
box("MockWeatherService", "MockWeatherService", "«concrete, no network»", [
    "- mockLocations : vector<Location>", "- mockCurrentWeather : CurrentWeather",
    "- mockForecast : vector<ForecastDay>", "- mockHourly : vector<HourlyWeather>",
    "- mockTimestamp : string", "- {static} toLower(text : string) : string"], [
    "+ searchLocations(cityName) : vector<Location>",
    "+ getCurrentWeather(location) : CurrentWeather",
    "+ getForecast(location, days) : vector<ForecastDay>",
    "+ getHourly(location, hours) : vector<HourlyWeather>"], x3, 13.2, w3)
y = boxes["MockWeatherService"][1] - 0.30
box("OpenMeteoService", "OpenMeteoService", "«concrete, async»", [
    "- m_manager : QNetworkAccessManager", "- m_timeoutMs : int",
    "- {typedef} BodyCallback"], [
    "+ searchLocations(cityName) : vector<Location>",
    "+ getCurrentWeather(location) : CurrentWeather",
    "+ getForecast(location, days) : vector<ForecastDay>",
    "+ getHourly(location, hours) : vector<HourlyWeather>",
    "+ searchLocationsAsync(cityName, onSuccess, onError) : void",
    "+ getCurrentWeatherAsync(location, onSuccess, onError) : void",
    "+ getForecastAsync(location, days, onSuccess, onError) : void",
    "+ getHourlyAsync(location, hours, onSuccess, onError) : void",
    "+ setTimeoutMs(milliseconds : int) : void",
    "+ getTimeoutMs() : int",
    "- fetch(url, onBody, onError) : void",
    "- get(url : QUrl) : string",
    "- buildSearchUrl(cityName) : QUrl",
    "- buildUrl(location, days) : QUrl",
    "- buildHourlyUrl(location) : QUrl",
    "- parseGeocodingJson(json) : vector<Location>",
    "- parseWeatherJson(json) : CurrentWeather",
    "- parseForecastJson(json) : vector<ForecastDay>",
    "- parseHourlyJson(json) : vector<HourlyWeather>"], x3, y, w3)

# ---------- column 4 : GUI ----------
x4, w4 = 16.35, 5.3
box("WeatherGUI", "WeatherGUI", "«Q_OBJECT»  extends QMainWindow", [
    "- m_service : unique_ptr<WeatherService>",
    "- m_recentSearches, m_choices : vector<Location>",
    "- m_selected : Location",
    "- m_useFahrenheit, m_useMph : bool",
    "- m_requestToken : int",
    "- m_current : CurrentWeather",
    "- m_forecast : vector<ForecastDay>",
    "- m_hourly : vector<HourlyWeather>",
    "- m_searchEdit : QLineEdit*",
    "- m_searchButton, m_unitButton, m_windUnitButton : QPushButton*",
    "- m_resultsList : QListWidget*",
    "- m_progressBar : QProgressBar*",
    "- m_cityLabel, m_tempLabel, m_conditionLabel : QLabel*",
    "- m_highLowLabel, m_metricsLabel : QLabel*",
    "- m_errorLabel, m_recentLabel, m_statusLabel : QLabel*",
    "- m_hourlyCard, m_hourlyContainer : QWidget*",
    "- m_forecastCard, m_forecastContainer : QWidget*",
    "- m_hourlyLayout : QHBoxLayout*",
    "- m_forecastLayout : QVBoxLayout*"], [
    "+ WeatherGUI(parent : QWidget* = nullptr)",
    "+ WeatherGUI(service : unique_ptr<WeatherService>, parent = nullptr)",
    "+ {virtual} ~WeatherGUI()",
    "- {slot} onSearchClicked() : void",
    "- {slot} onUnitToggled() : void",
    "- {slot} onWindUnitToggled() : void",
    "- {slot} onCityChosen() : void",
    "- searchCity(cityName : QString) : void",
    "- showCityChoices(places : vector<Location>) : void",
    "- hideCityChoices() : void",
    "- loadWeatherFor(place : Location) : void",
    "- displayCurrentWeather(data : CurrentWeather) : void",
    "- displayForecast(data : vector<ForecastDay>) : void",
    "- displayHourly(data : vector<HourlyWeather>) : void",
    "- clearWeatherData() : void",
    "- handleCityNotFound() : void",
    "- beginLoading(message : QString) : void",
    "- endLoading() : void",
    "- showError(message : QString) : void",
    "- updateRecentSearches(location : Location) : void",
    "- clearForecastRows() : void",
    "- clearHourlyColumns() : void"], x4, 13.2, w4)
y = boxes["WeatherGUI"][1] - 0.28
box("RangeBar", "RangeBar", "«file-local, QWidget»",
    ["- m_low, m_high, m_weekLow, m_weekHigh : double"],
    ["+ RangeBar(low, high, weekLow, weekHigh, parent)",
     "# paintEvent(event : QPaintEvent*) : void"], x4, y, w4)
y = boxes["RangeBar"][1] - 0.22
box("StarWidget", "StarWidget", "«file-local, QWidget»",
    ["- m_stars : QVector<QPointF>"],
    ["+ StarWidget(parent : QWidget* = nullptr)",
     "# paintEvent(event : QPaintEvent*) : void"], x4, y, w4)
y = boxes["StarWidget"][1] - 0.22
box("LoadState", "LoadState", "«struct, file-local»",
    ["- remaining : int", "- failed : bool", "- current : CurrentWeather",
     "- forecast : vector<ForecastDay>", "- hourly : vector<HourlyWeather>"], [], x4, y, w4)

# ---------- relations ----------
link("MockWeatherService", "WeatherService", anchor_a="left", anchor_b="top", label="")
link("OpenMeteoService", "WeatherService", anchor_a="left", anchor_b="bottom", label="")
link("WeatherGUI", "WeatherService", anchor_a="left", anchor_b="right", arrow="-|>", label="1  m_service")
link("WeatherException", "ErrorType", anchor_a="top", anchor_b="bottom")
link("RangeBar", "StarWidget", anchor_a="bottom", anchor_b="top", ls=":", label="")
link("StarWidget", "LoadState", anchor_a="bottom", anchor_b="top", ls=":", label="")

ax.text(0.35, 0.16, "Weather App - final class diagram (matches the final code)   |   "
        "open arrow = inheritance / composition,  dotted = file-local helper",
        fontsize=9.5, color="#4a5f85")

fig.savefig("/downloads/weatherapp/docs/uml-final.png", dpi=150, facecolor="white")
fig.savefig("/downloads/weatherapp/docs/uml-final.pdf", facecolor="white")
print("done")
