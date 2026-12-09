#ifndef WEATHERGUI_H
#define WEATHERGUI_H

#include <QMainWindow>
#include <memory>
#include <vector>

#include "weathercore.h"

class QHBoxLayout;
class QLabel;
class QLineEdit;
class QPushButton;
class QVBoxLayout;
class QWidget;

class WeatherGUI : public QMainWindow
{
    Q_OBJECT

public:
    explicit WeatherGUI(QWidget *parent = nullptr);
    ~WeatherGUI() override;

private slots:
    void onSearchClicked();
    void onUnitToggled();

private:
    void searchCity(const QString &cityName);
    void displayCurrentWeather(const CurrentWeather &data);
    void displayForecast(const std::vector<ForecastDay> &data);
    void displayHourly(const std::vector<HourlyWeather> &data);
    void showError(const QString &message);
    void updateRecentSearches(const Location &location);
    void clearForecastRows();
    void clearHourlyColumns();

    std::unique_ptr<WeatherService> m_service;
    std::vector<Location> m_recentSearches;
    bool m_useFahrenheit = false;

    CurrentWeather m_current;
    std::vector<ForecastDay> m_forecast;
    std::vector<HourlyWeather> m_hourly;

    QLineEdit *m_searchEdit = nullptr;
    QPushButton *m_searchButton = nullptr;
    QPushButton *m_unitButton = nullptr;
    QLabel *m_cityLabel = nullptr;
    QLabel *m_tempLabel = nullptr;
    QLabel *m_conditionLabel = nullptr;
    QLabel *m_highLowLabel = nullptr;
    QLabel *m_metricsLabel = nullptr;
    QWidget *m_hourlyContainer = nullptr;
    QHBoxLayout *m_hourlyLayout = nullptr;
    QWidget *m_forecastContainer = nullptr;
    QVBoxLayout *m_forecastLayout = nullptr;
    QLabel *m_errorLabel = nullptr;
    QLabel *m_recentLabel = nullptr;
    QLabel *m_statusLabel = nullptr;
};

#endif // WEATHERGUI_H
