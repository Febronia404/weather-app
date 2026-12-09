#ifndef WEATHERGUI_H
#define WEATHERGUI_H

#include <QMainWindow>
#include <memory>
#include <vector>

#include "weathercore.h"

class QHBoxLayout;
class QLabel;
class QLineEdit;
class QListWidget;
class QProgressBar;
class QPushButton;
class QVBoxLayout;
class QWidget;

class WeatherGUI : public QMainWindow
{
    Q_OBJECT

public:
    explicit WeatherGUI(QWidget *parent = nullptr);
    // بندخل الخدمة من بره (مفيد للاختبارات: Mock بدل Open-Meteo)
    explicit WeatherGUI(std::unique_ptr<WeatherService> service, QWidget *parent = nullptr);
    ~WeatherGUI() override;

private slots:
    void onSearchClicked();
    void onUnitToggled();
    void onWindUnitToggled();
    void onCityChosen();

private:
    void searchCity(const QString &cityName);
    void showCityChoices(const std::vector<Location> &places);
    void hideCityChoices();
    void loadWeatherFor(const Location &place);

    void displayCurrentWeather(const CurrentWeather &data);
    void displayForecast(const std::vector<ForecastDay> &data);
    void displayHourly(const std::vector<HourlyWeather> &data);

    void clearWeatherData();
    void handleCityNotFound();
    void beginLoading(const QString &message);
    void endLoading();
    void showError(const QString &message);
    void updateRecentSearches(const Location &location);
    void clearForecastRows();
    void clearHourlyColumns();

    std::unique_ptr<WeatherService> m_service;
    std::vector<Location> m_recentSearches;
    std::vector<Location> m_choices;      // المدن المطابقة اللي بتظهر في القائمة
    Location m_selected;
    bool m_useFahrenheit = false;
    bool m_useMph = false;
    int m_requestToken = 0;               // عشان نتجاهل ردود الطلبات القديمة

    CurrentWeather m_current;
    std::vector<ForecastDay> m_forecast;
    std::vector<HourlyWeather> m_hourly;

    QLineEdit *m_searchEdit = nullptr;
    QPushButton *m_searchButton = nullptr;
    QPushButton *m_unitButton = nullptr;
    QPushButton *m_windUnitButton = nullptr;
    QListWidget *m_resultsList = nullptr;
    QProgressBar *m_progressBar = nullptr;
    QLabel *m_cityLabel = nullptr;
    QLabel *m_tempLabel = nullptr;
    QLabel *m_conditionLabel = nullptr;
    QLabel *m_highLowLabel = nullptr;
    QLabel *m_metricsLabel = nullptr;
    QWidget *m_hourlyCard = nullptr;
    QWidget *m_hourlyContainer = nullptr;
    QHBoxLayout *m_hourlyLayout = nullptr;
    QWidget *m_forecastCard = nullptr;
    QWidget *m_forecastContainer = nullptr;
    QVBoxLayout *m_forecastLayout = nullptr;
    QLabel *m_errorLabel = nullptr;
    QLabel *m_recentLabel = nullptr;
    QLabel *m_statusLabel = nullptr;
};

#endif // WEATHERGUI_H
