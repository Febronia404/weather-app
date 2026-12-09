<h1 align="center">Weather App</h1>

<p align="center"><em>A small Windows weather app: type a city, see the current conditions, the next 5 days, and the weather hour by hour.</em></p>

![Current conditions](docs/screenshot-success.png)

## Why I built it

This started as my OOP course project: a desktop weather application, with the code organised into classes and inheritance. Instead of leaving it on fixed demo data, I pointed it at the real Open-Meteo API (free, no API key), so it opens on my own city and shows actual weather.

## What it does

- **City search**: type a name and you get a list of matching cities with their country next to each one (`Cairo, Egypt` / `Cairo, United States`). You pick the one you meant; nothing is picked for you.
- **Current conditions**: temperature, condition, humidity, wind speed and feels-like.
- **5-day forecast**: high and low per day, with a small bar showing where that day sits in the week's range.
- **Hour by hour**: the next 6 hours, with the first column marked `Now`, and every time in the city's own timezone rather than the laptop's clock.
- **Unit switching**: °C/°F and km/h/mph, both converted through `UnitConverter`.
- **Wrong city**: a clear red message, and every piece of the previous city's data is cleared immediately.
- **The window never freezes**: all network calls are asynchronous, there is a loading bar while fetching, and clear messages when the connection drops or a request times out.

## Screenshots

A city with more than one match:

![City picker](docs/screenshot-city-picker.png)

A city that does not exist (previous data cleared):

![Error banner](docs/screenshot-error.png)

## How it's built

C++17 with Qt 6 (Widgets + Network), built with CMake.

| File | What it does |
| --- | --- |
| `weathercore.h` | The model: `Location`, `CurrentWeather`, `ForecastDay`, `HourlyWeather`, `UnitConverter`, and the abstract `WeatherService` |
| `MockWeatherService.h` | A fake service with fixed data, works offline (for demos and tests) |
| `OpenMeteoService.h/.cpp` | The real service: async requests to Open-Meteo, timeouts, JSON parsing |
| `WeatherGUI.h/.cpp` | The interface: search, city list, display, units, loading and error states |
| `main.cpp` | Entry point |
| `tests/test_weatherapp.cpp` | A test program covering search, error and unit cases |
| `docs/` | Screenshots and the UML |

### The OOP side, in a few lines

- `WeatherService` is an abstract class holding the core operations (`searchLocations`, `getCurrentWeather`, `getForecast`, `getHourly`) as pure virtual, plus asynchronous versions with a default implementation.
- `OpenMeteoService` and `MockWeatherService` both inherit from it and implement the same operations two different ways. That is the polymorphism: the interface talks to `WeatherService` and never needs to know which implementation is behind it.
- The data lives in separate classes (`Location`, `CurrentWeather`, `ForecastDay`, `HourlyWeather`), all private members with getters, which is the encapsulation part.
- `WeatherException` inherits from `std::runtime_error` and carries an `ErrorType`, so the interface can tell "city not found" apart from "the network is down".
- `UnitConverter` is a small class of static methods for the unit conversions.

Full diagram: [docs/uml-final.png](docs/uml-final.png), with a [PDF version](docs/uml-final.pdf) for zooming and printing.

## Open and run it

1. Download the project (Code, then Download ZIP) and extract it.
2. Open Qt Creator, then **File → Open File or Project**, and pick `CMakeLists.txt`.
3. Choose the kit **Desktop Qt 6.12.1 MinGW 64-bit**, then **Configure Project**.
4. Press the green Run button. The app opens on a default city; change it from the search box.

Without Qt Creator:

```
cmake -S . -B build
cmake --build build
```

### Tests (optional)

```
cmake -S . -B build -DWEATHERAPP_BUILD_TESTS=ON
cmake --build build
./build/WeatherAppTests
```

## Things worth knowing

- The app needs an internet connection for its data; offline it shows a clear message and never displays stale numbers as if they were new.
- Weather data comes from [Open-Meteo](https://open-meteo.com/), which is free and open and needs no key.
- `MockWeatherService` is not used by the app itself; it exists for the write-up and the tests.

## Who's behind it

A second-year AI student who likes building small tools for herself instead of waiting for someone else to build them. This is one of them.
