#include "WeatherGUI.h"
#include "OpenMeteoService.h"

#include <QApplication>
#include <QDate>
#include <QDateTime>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QLineEdit>
#include <QListWidget>
#include <QPaintEvent>
#include <QProgressBar>
#include <QRandomGenerator>
#include <QRadialGradient>
#include <QPainter>
#include <QPushButton>
#include <QSizePolicy>
#include <QStringList>
#include <QTime>
#include <QTimer>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>

#include <functional>
#include <memory>

// شكل صغير يعبّر عن حالة الجو
static QString weatherEmoji(int code)
{
    if (code == 0) return "☀️";
    if (code == 1) return "🌤";
    if (code == 2) return "⛅";
    if (code == 3) return "☁️";
    if (code == 45 || code == 48) return "🌫";
    if (code >= 51 && code <= 57) return "🌦";
    if (code >= 61 && code <= 67) return "🌧";
    if (code >= 71 && code <= 77) return "❄️";
    if (code >= 80 && code <= 82) return "🌧";
    if (code >= 85 && code <= 86) return "🌨";
    if (code >= 95) return "⛈";
    return "•";
}

// شريط بسيط بيوضح مدى الحرارة في اليوم بالنسبة للأسبوع
class RangeBar : public QWidget
{
public:
    RangeBar(double low, double high, double weekLow, double weekHigh, QWidget *parent = nullptr)
        : QWidget(parent), m_low(low), m_high(high), m_weekLow(weekLow), m_weekHigh(weekHigh)
    {
        setMinimumHeight(7);
        setMaximumHeight(7);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);

        painter.setBrush(QColor(255, 255, 255, 30));
        painter.drawRoundedRect(QRectF(0, 0, width(), height()), 3.5, 3.5);

        const double span = (m_weekHigh - m_weekLow) > 0.1 ? (m_weekHigh - m_weekLow) : 1.0;
        const double usable = width() - 10.0;
        const int startX = int(5 + (m_low - m_weekLow) / span * usable);
        const int endX = int(5 + (m_high - m_weekLow) / span * usable);
        const int barWidth = qMax(8, endX - startX);

        QLinearGradient gradient(startX, 0, startX + barWidth, 0);
        gradient.setColorAt(0.0, QColor(122, 205, 255));
        gradient.setColorAt(1.0, QColor(255, 204, 112));
        painter.setBrush(gradient);
        painter.drawRoundedRect(QRectF(startX, 0, barWidth, height()), 3.5, 3.5);
    }

private:
    double m_low;
    double m_high;
    double m_weekLow;
    double m_weekHigh;
};

// خلفية سماوية بنجوم
class StarWidget : public QWidget
{
public:
    explicit StarWidget(QWidget *parent = nullptr) : QWidget(parent)
    {
        for (int i = 0; i < 150; ++i) {
            m_stars.append(QPointF(QRandomGenerator::global()->bounded(1000) / 1000.0,
                                   QRandomGenerator::global()->bounded(1000) / 1000.0));
        }
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        QLinearGradient gradient(0, 0, width() * 0.4, height());
        gradient.setColorAt(0.0, QColor(7, 12, 28));
        gradient.setColorAt(0.55, QColor(19, 28, 59));
        gradient.setColorAt(1.0, QColor(34, 48, 92));
        painter.fillRect(rect(), gradient);

        painter.setPen(Qt::NoPen);
        for (int i = 0; i < m_stars.size(); ++i) {
            const QPointF &star = m_stars.at(i);
            const qreal radius = (i % 7 == 0) ? 1.6 : 1.0;
            painter.setBrush(QColor(255, 255, 255, (i % 7 == 0) ? 200 : 120));
            painter.drawEllipse(QPointF(star.x() * width(), star.y() * height()), radius, radius);
        }

        QRadialGradient glow(width() * 0.3, height() * 0.2, width() * 0.75);
        glow.setColorAt(0.0, QColor(120, 150, 220, 60));
        glow.setColorAt(1.0, QColor(120, 150, 220, 0));
        painter.setBrush(glow);
        painter.drawRect(rect());
    }

private:
    QVector<QPointF> m_stars;
};

// حالة تحميل واحدة: بنجمع فيها الـ3 ردود (الحالي + التوقعات + الساعات)
namespace {
struct LoadState
{
    int remaining = 3;
    bool failed = false;
    CurrentWeather current;
    std::vector<ForecastDay> forecast;
    std::vector<HourlyWeather> hourly;
};
} // namespace

WeatherGUI::WeatherGUI(QWidget *parent)
    : WeatherGUI(std::make_unique<OpenMeteoService>(), parent)
{
}

WeatherGUI::WeatherGUI(std::unique_ptr<WeatherService> service, QWidget *parent)
    : QMainWindow(parent),
      m_service(std::move(service))
{
    if (!m_service)
        m_service = std::make_unique<OpenMeteoService>();

    setWindowTitle("Weather");
    resize(470, 820);

    auto *central = new StarWidget(this);
    auto *layout = new QVBoxLayout(central);
    layout->setContentsMargins(18, 18, 18, 16);
    layout->setSpacing(14);

    auto *topRow = new QHBoxLayout();
    topRow->setSpacing(8);
    m_searchEdit = new QLineEdit(central);
    m_searchEdit->setPlaceholderText("City name...");
    m_searchButton = new QPushButton("Search", central);
    m_unitButton = new QPushButton("°C / °F", central);
    m_unitButton->setObjectName("unitButton");
    m_windUnitButton = new QPushButton("km/h", central);
    m_windUnitButton->setObjectName("windUnitButton");
    m_windUnitButton->setToolTip("Switch wind speed unit: km/h / mph");
    topRow->addWidget(m_searchEdit, 1);
    topRow->addWidget(m_searchButton);
    topRow->addWidget(m_unitButton);
    topRow->addWidget(m_windUnitButton);
    layout->addLayout(topRow);

    // قائمة المدن المطابقة للاسم اللي المستخدم كتبه
    m_resultsList = new QListWidget(central);
    m_resultsList->setObjectName("resultsList");
    m_resultsList->setMaximumHeight(150);
    m_resultsList->setVisible(false);
    layout->addWidget(m_resultsList);

    // شريط تحميل بيبان وقت أي طلب
    m_progressBar = new QProgressBar(central);
    m_progressBar->setObjectName("loadingBar");
    m_progressBar->setRange(0, 0);
    m_progressBar->setTextVisible(false);
    m_progressBar->setFixedHeight(4);
    m_progressBar->setVisible(false);
    layout->addWidget(m_progressBar);

    m_errorLabel = new QLabel("", central);
    m_errorLabel->setObjectName("errorBanner");
    m_errorLabel->setWordWrap(true);
    m_errorLabel->hide();
    layout->addWidget(m_errorLabel);

    m_cityLabel = new QLabel("", central);
    m_cityLabel->setObjectName("cityLabel");
    m_cityLabel->setAlignment(Qt::AlignHCenter);
    layout->addWidget(m_cityLabel);

    m_tempLabel = new QLabel("", central);
    m_tempLabel->setObjectName("tempLabel");
    m_tempLabel->setAlignment(Qt::AlignHCenter);
    layout->addWidget(m_tempLabel);

    m_conditionLabel = new QLabel("", central);
    m_conditionLabel->setObjectName("conditionLabel");
    m_conditionLabel->setAlignment(Qt::AlignHCenter);
    layout->addWidget(m_conditionLabel);

    m_highLowLabel = new QLabel("", central);
    m_highLowLabel->setObjectName("highLowLabel");
    m_highLowLabel->setAlignment(Qt::AlignHCenter);
    layout->addWidget(m_highLowLabel);

    m_metricsLabel = new QLabel("", central);
    m_metricsLabel->setObjectName("metricsLabel");
    m_metricsLabel->setAlignment(Qt::AlignHCenter);
    layout->addWidget(m_metricsLabel);

    auto *hourlyCard = new QFrame(central);
    hourlyCard->setObjectName("card");
    hourlyCard->setVisible(false);
    m_hourlyCard = hourlyCard;
    auto *hourlyCardLayout = new QVBoxLayout(hourlyCard);
    hourlyCardLayout->setContentsMargins(14, 12, 14, 12);
    hourlyCardLayout->setSpacing(8);

    auto *hourlyTitle = new QLabel("Conditions", hourlyCard);
    hourlyTitle->setObjectName("sectionTitle");
    hourlyCardLayout->addWidget(hourlyTitle);

    m_hourlyContainer = new QWidget(hourlyCard);
    m_hourlyLayout = new QHBoxLayout(m_hourlyContainer);
    m_hourlyLayout->setContentsMargins(0, 0, 0, 0);
    m_hourlyLayout->setSpacing(6);
    hourlyCardLayout->addWidget(m_hourlyContainer);

    layout->addWidget(hourlyCard);

    auto *card = new QFrame(central);
    card->setObjectName("card");
    card->setVisible(false);
    m_forecastCard = card;
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(14, 12, 14, 12);
    cardLayout->setSpacing(6);

    auto *cardTitle = new QLabel("5-Day Forecast", card);
    cardTitle->setObjectName("sectionTitle");
    cardLayout->addWidget(cardTitle);

    m_forecastContainer = new QWidget(card);
    m_forecastLayout = new QVBoxLayout(m_forecastContainer);
    m_forecastLayout->setContentsMargins(0, 0, 0, 0);
    m_forecastLayout->setSpacing(6);
    cardLayout->addWidget(m_forecastContainer);

    layout->addWidget(card);
    layout->addStretch(1);

    m_recentLabel = new QLabel("", central);
    m_recentLabel->setObjectName("recentLabel");
    layout->addWidget(m_recentLabel);

    m_statusLabel = new QLabel("", central);
    m_statusLabel->setObjectName("statusLabel");
    m_statusLabel->setWordWrap(true);
    layout->addWidget(m_statusLabel);

    setCentralWidget(central);

    setStyleSheet(R"(
        QWidget { font-family: "Segoe UI"; }
        QLineEdit {
            background: rgba(255, 255, 255, 0.10);
            border: 1px solid rgba(255, 255, 255, 0.14);
            border-radius: 9px;
            padding: 9px 12px;
            font-size: 13px;
            color: #ffffff;
        }
        QLineEdit:focus { border: 1px solid rgba(120, 170, 255, 0.8); }
        QPushButton {
            background: rgba(255, 255, 255, 0.14);
            color: #ffffff;
            border: none;
            border-radius: 9px;
            padding: 9px 16px;
            font-size: 13px;
            font-weight: bold;
        }
        QPushButton:hover { background: rgba(255, 255, 255, 0.22); }
        QPushButton:disabled { color: rgba(255, 255, 255, 0.45); }
        QPushButton#unitButton { color: #cfe0ff; }
        QPushButton#windUnitButton { color: #cfe0ff; font-size: 11px; padding: 9px 10px; }
        QListWidget#resultsList {
            background: rgba(255, 255, 255, 0.08);
            border: 1px solid rgba(255, 255, 255, 0.16);
            border-radius: 10px;
            color: #ffffff;
            font-size: 13px;
            padding: 4px;
            outline: none;
        }
        QListWidget#resultsList::item { padding: 7px 8px; border-radius: 7px; }
        QListWidget#resultsList::item:hover { background: rgba(255, 255, 255, 0.12); }
        QListWidget#resultsList::item:selected { background: rgba(120, 170, 255, 0.45); }
        QProgressBar#loadingBar {
            background: rgba(255, 255, 255, 0.10);
            border: none;
            border-radius: 2px;
        }
        QProgressBar#loadingBar::chunk { background: rgba(120, 170, 255, 0.9); border-radius: 2px; }
        QFrame#card {
            background: rgba(255, 255, 255, 0.06);
            border: 1px solid rgba(255, 255, 255, 0.09);
            border-radius: 18px;
        }
        QLabel#cityLabel { color: #ffffff; font-size: 26px; font-weight: 500; }
        QLabel#tempLabel { color: #ffffff; font-size: 62px; font-weight: 300; }
        QLabel#conditionLabel { color: #dbe6ff; font-size: 15px; }
        QLabel#highLowLabel { color: #a9bad8; font-size: 13px; }
        QLabel#metricsLabel { color: #8b9cc0; font-size: 11px; }
        QLabel#sectionTitle { color: #ffffff; font-size: 13px; font-weight: bold; }
        QLabel#recentLabel { color: #8b9cc0; font-size: 11px; }
        QLabel#errorBanner {
            background: rgba(255, 92, 92, 0.18);
            border: 1px solid rgba(255, 120, 120, 0.55);
            border-radius: 10px;
            padding: 10px 12px;
            color: #ffd7d7;
            font-size: 13px;
            font-weight: bold;
        }
        QLabel#statusLabel { color: #8b9cc0; font-size: 11px; }
        QLabel#dayName { color: #ffffff; font-size: 13px; }
        QLabel#dayIcon { font-size: 18px; }
        QLabel#dayMin { color: #a9bad8; font-size: 13px; }
        QLabel#dayMax { color: #ffffff; font-size: 13px; }
        QLabel#hourName { color: #a9bad8; font-size: 11px; }
        QLabel#hourIcon { font-size: 18px; }
        QLabel#hourTemp { color: #ffffff; font-size: 13px; font-weight: bold; }
    )");

    connect(m_searchButton, &QPushButton::clicked, this, &WeatherGUI::onSearchClicked);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &WeatherGUI::onSearchClicked);
    connect(m_unitButton, &QPushButton::clicked, this, &WeatherGUI::onUnitToggled);
    connect(m_windUnitButton, &QPushButton::clicked, this, &WeatherGUI::onWindUnitToggled);
    connect(m_resultsList, &QListWidget::itemClicked, this,
            [this](QListWidgetItem *) { onCityChosen(); });
    connect(m_resultsList, &QListWidget::itemActivated, this,
            [this](QListWidgetItem *) { onCityChosen(); });

    // أول ما البرنامج يفتح، بيجيب مدينة المستخدم على طول
    m_searchEdit->setText("Kafr El Sheikh");
    QTimer::singleShot(200, this, [this]() { onSearchClicked(); });
}

WeatherGUI::~WeatherGUI() = default;

// ================== البحث عن مدينة ==================
void WeatherGUI::onSearchClicked()
{
    const QString city = m_searchEdit->text().trimmed();
    if (city.isEmpty()) {
        showError("Type a city name first.");
        return;
    }
    searchCity(city);
}

// بيبعت طلب البحث، ولما الرد يوصل: مدينة واحدة -> نعرضها،
// أكتر من مدينة -> نعرضهم في قائمة والمستخدم يختار
void WeatherGUI::searchCity(const QString &cityName)
{
    const int token = ++m_requestToken;

    hideCityChoices();
    m_errorLabel->hide();
    beginLoading("Searching for \"" + cityName + "\"...");

    m_service->searchLocationsAsync(
        cityName.toStdString(),
        [this, token](std::vector<Location> places) {
            if (token != m_requestToken)
                return;                       // رد قديم، مش بنستخدمه
            endLoading();

            if (places.empty()) {
                handleCityNotFound();
                return;
            }
            if (places.size() == 1) {
                loadWeatherFor(places.front());
                return;
            }
            showCityChoices(places);
        },
        [this, token](std::string message, ErrorType type) {
            if (token != m_requestToken)
                return;
            endLoading();

            if (type == ErrorType::NOT_FOUND) {
                handleCityNotFound();
                return;
            }
            clearWeatherData();
            showError(QString::fromStdString(message));
        });
}

void WeatherGUI::showCityChoices(const std::vector<Location> &places)
{
    m_choices = places;
    m_resultsList->clear();

    for (const Location &place : places) {
        auto *item = new QListWidgetItem(QString::fromStdString(place.getDisplayName()),
                                        m_resultsList);
        item->setToolTip(QString::fromStdString(place.getDisplayName()));
    }

    m_resultsList->setCurrentRow(0);
    m_resultsList->setVisible(true);
    m_statusLabel->setText("More than one city matches - pick the one you mean.");
}

void WeatherGUI::hideCityChoices()
{
    m_resultsList->setVisible(false);
    m_resultsList->clear();
    m_choices.clear();
}

void WeatherGUI::onCityChosen()
{
    const int row = m_resultsList->currentRow();
    if (row < 0 || row >= int(m_choices.size()))
        return;

    const Location place = m_choices[size_t(row)];
    hideCityChoices();
    m_searchEdit->setText(QString::fromStdString(place.getCityName()));
    loadWeatherFor(place);
}

// بيجيب الطقس الحالي + التوقعات + الساعات لنفس المدينة
void WeatherGUI::loadWeatherFor(const Location &place)
{
    const int token = ++m_requestToken;
    m_selected = place;

    clearWeatherData();                       // بيانات المدينة القديمة تتمسح فورًا
    m_cityLabel->setText(QString::fromStdString(place.getDisplayName()));
    beginLoading("Loading weather for "
                 + QString::fromStdString(place.getDisplayName()) + "...");

    auto state = std::make_shared<LoadState>();

    std::function<void()> finish = [this, token, state]() {
        if (token != m_requestToken || state->failed)
            return;

        endLoading();
        m_current = state->current;
        m_forecast = state->forecast;
        m_hourly = state->hourly;

        displayCurrentWeather(m_current);
        displayHourly(m_hourly);
        displayForecast(m_forecast);
        updateRecentSearches(m_selected);

        const QDateTime stamp = QDateTime::fromString(
            QString::fromStdString(m_current.getTimestamp()), Qt::ISODate);
        m_statusLabel->setText("Last updated: "
                               + (stamp.isValid() ? stamp.toString("HH:mm")
                                                  : QString::fromStdString(m_current.getTimestamp())));
    };

    auto fail = [this, token, state](std::string message, ErrorType type) {
        if (token != m_requestToken || state->failed)
            return;
        state->failed = true;
        endLoading();
        clearWeatherData();

        if (type == ErrorType::NOT_FOUND) {
            handleCityNotFound();
            return;
        }
        showError(QString::fromStdString(message));
    };

    m_service->getCurrentWeatherAsync(
        place,
        [this, token, state, finish](CurrentWeather current) {
            if (token != m_requestToken || state->failed)
                return;
            state->current = current;
            if (--state->remaining == 0)
                finish();
        },
        fail);

    m_service->getForecastAsync(
        place, 5,
        [this, token, state, finish](std::vector<ForecastDay> forecast) {
            if (token != m_requestToken || state->failed)
                return;
            state->forecast = forecast;
            if (--state->remaining == 0)
                finish();
        },
        fail);

    m_service->getHourlyAsync(
        place, 12,
        [this, token, state, finish](std::vector<HourlyWeather> hourly) {
            if (token != m_requestToken || state->failed)
                return;
            state->hourly = hourly;
            if (--state->remaining == 0)
                finish();
        },
        fail);
}

// ================== تبديل الوحدات ==================
void WeatherGUI::onUnitToggled()
{
    m_useFahrenheit = !m_useFahrenheit;
    if (m_current.getCondition().empty())
        return;

    displayCurrentWeather(m_current);
    displayHourly(m_hourly);
    displayForecast(m_forecast);
}

// km/h <-> mph
void WeatherGUI::onWindUnitToggled()
{
    m_useMph = !m_useMph;
    m_windUnitButton->setText(m_useMph ? "mph" : "km/h");
    if (m_current.getCondition().empty())
        return;

    displayCurrentWeather(m_current);
}

// ================== العرض ==================
void WeatherGUI::displayCurrentWeather(const CurrentWeather &data)
{
    double temperature = data.getTemperature();
    double feelsLike = data.getFeelsLike();
    QString unit = "°C";

    if (m_useFahrenheit) {
        temperature = UnitConverter::celsiusToFahrenheit(temperature);
        feelsLike = UnitConverter::celsiusToFahrenheit(feelsLike);
        unit = "°F";
    }

    // سرعة الرياح بتتحول بالـUnitConverter حسب الوحدة المختارة
    double wind = data.getWindSpeed();
    QString windUnit = " km/h";
    if (m_useMph) {
        wind = UnitConverter::kmhToMph(wind);
        windUnit = " mph";
    }

    m_tempLabel->setText(QString::number(temperature, 'f', 0) + "°");
    m_conditionLabel->setText(weatherEmoji(data.getWeatherCode()) + "  "
                              + QString::fromStdString(data.getCondition()));
    m_metricsLabel->setText("Humidity " + QString::number(data.getHumidity()) + "%    ·    Wind "
                            + QString::number(wind, 'f', 0) + windUnit + "    ·    Feels "
                            + QString::number(feelsLike, 'f', 0) + unit);

    if (!m_forecast.empty()) {
        double low = m_forecast.front().getMinTemp();
        double high = m_forecast.front().getMaxTemp();
        if (m_useFahrenheit) {
            low = UnitConverter::celsiusToFahrenheit(low);
            high = UnitConverter::celsiusToFahrenheit(high);
        }
        m_highLowLabel->setText("H:" + QString::number(high, 'f', 0) + "°   L:"
                                + QString::number(low, 'f', 0) + "°");
    }
}

void WeatherGUI::clearForecastRows()
{
    while (QLayoutItem *item = m_forecastLayout->takeAt(0)) {
        if (item->widget())
            item->widget()->deleteLater();
        delete item;
    }
}

void WeatherGUI::clearHourlyColumns()
{
    while (QLayoutItem *item = m_hourlyLayout->takeAt(0)) {
        if (item->widget())
            item->widget()->deleteLater();
        delete item;
    }
}

// Hourly: بنحدد الساعة الحالية بتوقيت المدينة اللي جاية من Open-Meteo
// (utc_offset_seconds) مش بتوقيت الجهاز
void WeatherGUI::displayHourly(const std::vector<HourlyWeather> &data)
{
    clearHourlyColumns();
    if (data.empty())
        return;

    if (m_hourlyCard)
        m_hourlyCard->setVisible(true);

    const int utcOffsetSeconds = data.front().getUtcOffsetSeconds();
    const QDateTime cityNow = QDateTime::currentDateTimeUtc().addSecs(utcOffsetSeconds);
    const QDateTime thisHour(cityNow.date(), QTime(cityNow.time().hour(), 0));

    int startIndex = 0;
    bool foundCurrentHour = false;
    for (int i = 0; i < int(data.size()); ++i) {
        const QDateTime stamp = QDateTime::fromString(
            QString::fromStdString(data[size_t(i)].getTime()), Qt::ISODate);
        if (stamp.isValid() && stamp >= thisHour) {
            startIndex = i;
            foundCurrentHour = true;
            break;
        }
    }
    if (!foundCurrentHour)
        startIndex = qMax(0, int(data.size()) - 6);

    const int count = qMin(6, int(data.size()) - startIndex);
    for (int i = 0; i < count; ++i) {
        const HourlyWeather &hour = data[size_t(startIndex + i)];

        auto *column = new QWidget(m_hourlyContainer);
        auto *columnLayout = new QVBoxLayout(column);
        columnLayout->setContentsMargins(0, 0, 0, 0);
        columnLayout->setSpacing(4);

        QString hourText = "Now";
        if (i > 0) {
            const QDateTime stamp = QDateTime::fromString(
                QString::fromStdString(hour.getTime()), Qt::ISODate);
            hourText = stamp.isValid() ? stamp.toString("hAP") : "";
        }

        auto *hourLabel = new QLabel(hourText, column);
        hourLabel->setObjectName("hourName");
        hourLabel->setAlignment(Qt::AlignHCenter);
        columnLayout->addWidget(hourLabel);

        auto *iconLabel = new QLabel(weatherEmoji(hour.getWeatherCode()), column);
        iconLabel->setObjectName("hourIcon");
        iconLabel->setAlignment(Qt::AlignHCenter);
        columnLayout->addWidget(iconLabel);

        double temperature = hour.getTemperature();
        if (m_useFahrenheit)
            temperature = UnitConverter::celsiusToFahrenheit(temperature);

        auto *tempLabel = new QLabel(QString::number(temperature, 'f', 0) + "°", column);
        tempLabel->setObjectName("hourTemp");
        tempLabel->setAlignment(Qt::AlignHCenter);
        columnLayout->addWidget(tempLabel);

        m_hourlyLayout->addWidget(column, 1);
    }
}

void WeatherGUI::displayForecast(const std::vector<ForecastDay> &data)
{
    clearForecastRows();
    if (data.empty())
        return;

    if (m_forecastCard)
        m_forecastCard->setVisible(true);

    double weekLow = 100.0;
    double weekHigh = -100.0;
    for (const ForecastDay &day : data) {
        double low = day.getMinTemp();
        double high = day.getMaxTemp();
        if (m_useFahrenheit) {
            low = UnitConverter::celsiusToFahrenheit(low);
            high = UnitConverter::celsiusToFahrenheit(high);
        }
        weekLow = qMin(weekLow, low);
        weekHigh = qMax(weekHigh, high);
    }

    for (const ForecastDay &day : data) {
        double low = day.getMinTemp();
        double high = day.getMaxTemp();
        if (m_useFahrenheit) {
            low = UnitConverter::celsiusToFahrenheit(low);
            high = UnitConverter::celsiusToFahrenheit(high);
        }

        auto *row = new QWidget(m_forecastContainer);
        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 4, 0, 4);
        rowLayout->setSpacing(10);

        const QDate date = QDate::fromString(QString::fromStdString(day.getDate()), Qt::ISODate);
        auto *nameLabel = new QLabel(date.isValid() ? date.toString("ddd")
                                                    : QString::fromStdString(day.getDate()), row);
        nameLabel->setObjectName("dayName");
        nameLabel->setFixedWidth(46);
        rowLayout->addWidget(nameLabel);

        auto *iconLabel = new QLabel(weatherEmoji(day.getWeatherCode()), row);
        iconLabel->setObjectName("dayIcon");
        iconLabel->setFixedWidth(30);
        iconLabel->setAlignment(Qt::AlignHCenter);
        rowLayout->addWidget(iconLabel);

        auto *minLabel = new QLabel(QString::number(low, 'f', 0) + "°", row);
        minLabel->setObjectName("dayMin");
        minLabel->setFixedWidth(34);
        minLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        rowLayout->addWidget(minLabel);

        rowLayout->addWidget(new RangeBar(low, high, weekLow, weekHigh, row), 1);

        auto *maxLabel = new QLabel(QString::number(high, 'f', 0) + "°", row);
        maxLabel->setObjectName("dayMax");
        maxLabel->setFixedWidth(34);
        maxLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        rowLayout->addWidget(maxLabel);

        m_forecastLayout->addWidget(row);
    }
}

// ================== حالات الواجهة ==================
// بتمسح كل بيانات المدينة القديمة من الشاشة
void WeatherGUI::clearWeatherData()
{
    m_current = CurrentWeather();
    m_forecast.clear();
    m_hourly.clear();

    m_cityLabel->clear();
    m_tempLabel->clear();
    m_conditionLabel->clear();
    m_highLowLabel->clear();
    m_metricsLabel->clear();

    clearForecastRows();
    clearHourlyColumns();

    if (m_hourlyCard)
        m_hourlyCard->setVisible(false);
    if (m_forecastCard)
        m_forecastCard->setVisible(false);
}

// البحث فشل: نمسح كل حاجة ونقول للمستخدم يكتب اسم صح
void WeatherGUI::handleCityNotFound()
{
    clearWeatherData();
    hideCityChoices();
    showError("City not found. Please enter a valid city name.");
    m_searchEdit->setFocus();
    m_searchEdit->selectAll();
}

void WeatherGUI::beginLoading(const QString &message)
{
    m_progressBar->setVisible(true);
    m_searchButton->setEnabled(false);
    m_statusLabel->setStyleSheet("");
    m_statusLabel->setText(message);
}

void WeatherGUI::endLoading()
{
    m_progressBar->setVisible(false);
    m_searchButton->setEnabled(true);
}

void WeatherGUI::showError(const QString &message)
{
    m_errorLabel->setText("⚠  " + message);
    m_errorLabel->show();
    m_statusLabel->setStyleSheet("");
    m_statusLabel->clear();
}

void WeatherGUI::updateRecentSearches(const Location &location)
{
    for (auto it = m_recentSearches.begin(); it != m_recentSearches.end(); ++it) {
        if (it->getDisplayName() == location.getDisplayName()) {
            m_recentSearches.erase(it);
            break;
        }
    }
    m_recentSearches.insert(m_recentSearches.begin(), location);
    if (m_recentSearches.size() > 4)
        m_recentSearches.pop_back();

    QStringList names;
    for (const Location &loc : m_recentSearches)
        names << QString::fromStdString(loc.getDisplayName());
    m_recentLabel->setText("Recent: " + names.join("   "));
}
