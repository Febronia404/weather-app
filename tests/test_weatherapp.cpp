// برنامج اختبار للتطبيق كله (من غير Qt Test framework)
// بيشتغل على نسخة Mock (من غير انترنت) وعلى Open-Meteo الحقيقي،
// وبيختبر الحالات اللي مطلوبة في ورقة المشروع.
//
// البناء (اختياري):
//   cmake .. -DWEATHERAPP_BUILD_TESTS=ON && make && ./WeatherAppTests

#include <QApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QThread>

#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "MockWeatherService.h"
#include "OpenMeteoService.h"
#include "WeatherGUI.h"

static int g_failures = 0;
static int g_checks = 0;

static void check(bool condition, const QString &what, const QString &detail = QString())
{
    ++g_checks;
    if (condition) {
        std::printf("  PASS  %s\n", qPrintable(what));
    } else {
        ++g_failures;
        std::printf("  FAIL  %s%s%s\n", qPrintable(what),
                    detail.isEmpty() ? "" : "  ->  ", qPrintable(detail));
    }
    std::fflush(stdout);
}

static bool waitFor(const std::function<bool()> &condition, int timeoutMs = 20000)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
        if (condition())
            return true;
        QThread::msleep(20);
    }
    return condition();
}

static void pump(int milliseconds)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < milliseconds) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        // الودجتس القديمة بتتشال بـdeleteLater، فلازم ننفذ الحذف
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QThread::msleep(10);
    }
}

// خدمة دايمًا بتفشل، عشان نختبر رسالة انقطاع الإنترنت
class FailingWeatherService : public WeatherService
{
public:
    std::vector<Location> searchLocations(const std::string &) override
    {
        throw WeatherException("No internet connection. Check your network and try again.",
                               ErrorType::NETWORK);
    }
    CurrentWeather getCurrentWeather(const Location &) override
    {
        throw WeatherException("No internet connection.", ErrorType::NETWORK);
    }
    std::vector<ForecastDay> getForecast(const Location &, int) override
    {
        throw WeatherException("No internet connection.", ErrorType::NETWORK);
    }
    std::vector<HourlyWeather> getHourly(const Location &, int) override
    {
        throw WeatherException("No internet connection.", ErrorType::NETWORK);
    }
};

static QLabel *label(WeatherGUI &window, const QString &objectName)
{
    return window.findChild<QLabel *>(objectName);
}

static QString text(WeatherGUI &window, const QString &objectName)
{
    QLabel *found = label(window, objectName);
    return found ? found->text() : QString("<missing>");
}

static bool visible(WeatherGUI &window, const QString &objectName)
{
    QWidget *found = window.findChild<QWidget *>(objectName);
    return found && found->isVisible();
}

static void typeCity(WeatherGUI &window, const QString &city)
{
    QLineEdit *edit = window.findChild<QLineEdit *>();
    edit->setText(city);
    QMetaObject::invokeMethod(&window, "onSearchClicked");
}

// ================== اختبارات النسخة الـMock ==================
static void testMockService()
{
    std::printf("\n[Mock] بحث عن مدينة صحيحة + قائمة المدن المطابقة\n");

    WeatherGUI window(std::make_unique<MockWeatherService>());
    window.show();
    pump(100);

    // مدينة واحدة بس -> تتعرض على طول
    typeCity(window, "Alexandria");
    waitFor([&]() { return visible(window, "resultsList"); });
    QListWidget *realList = window.findChild<QListWidget *>("resultsList");
    if (realList && realList->isVisible()) {
        realList->setCurrentRow(0);
        QMetaObject::invokeMethod(&window, "onCityChosen");
    }
    waitFor([&]() { return !text(window, "tempLabel").isEmpty(); });
    pump(150);
    check(text(window, "cityLabel").contains("Alexandria"),
          "مدينة واحدة: الاسم ظاهر", text(window, "cityLabel"));
    check(!text(window, "tempLabel").isEmpty(), "مدينة واحدة: الحرارة ظاهرة",
          text(window, "tempLabel"));

    // أكتر من نتيجة -> قائمة، ومفيش اختيار تلقائي
    std::printf("\n[Mock] مدينة ليها أكتر من نتيجة\n");
    typeCity(window, "Cairo");
    waitFor([&]() { return visible(window, "resultsList"); });
    QListWidget *list = window.findChild<QListWidget *>("resultsList");
    check(list && list->count() == 2, "قائمة فيها نتيجتين",
          list ? QString::number(list->count()) : "no list");
    window.grab().save("/downloads/weatherapp/docs/screenshot-city-list.png");
    check(list && list->item(0)->text().contains(", "),
          "كل نتيجة فيها المدينة والبلد", list && list->count() ? list->item(0)->text() : "");
    check(text(window, "cityLabel").contains("Alexandria"),
          "مفيش اختيار تلقائي: بيانات المدينة القديمة زي ما هي",
          text(window, "cityLabel"));

    // اختيار من القائمة
    std::printf("\n[Mock] اختيار مدينة من النتائج\n");
    list->setCurrentRow(1);
    QMetaObject::invokeMethod(&window, "onCityChosen");
    waitFor([&]() { return text(window, "cityLabel").contains("United States"); });
    pump(150);
    check(text(window, "cityLabel").contains("Cairo, United States"),
          "المدينة المختارة هي اللي اتعرضت", text(window, "cityLabel"));
    check(!visible(window, "resultsList"), "القائمة اختفت بعد الاختيار");

    // التوقعات والساعات
    std::printf("\n[Mock] التوقعات والساعات\n");
    check(window.findChildren<QLabel *>("dayName").size() == 5, "5 أيام في التوقعات",
          QString::number(window.findChildren<QLabel *>("dayName").size()));
    check(window.findChildren<QLabel *>("hourName").size() == 6, "6 ساعات في Hourly",
          QString::number(window.findChildren<QLabel *>("hourName").size()));
    check(window.findChildren<QLabel *>("hourName").value(0)
              && window.findChildren<QLabel *>("hourName").value(0)->text() == "Now",
          "أول عمود مكتوب عليه Now");

    // تبديل الوحدات
    std::printf("\n[Mock] تبديل وحدات الحرارة والرياح\n");
    const QString celsiusMetrics = text(window, "metricsLabel");
    const QString celsiusTemp = text(window, "tempLabel");
    check(celsiusMetrics.contains("km/h"), "الرياح في الأول km/h", celsiusMetrics);
    QMetaObject::invokeMethod(&window, "onUnitToggled");
    check(text(window, "metricsLabel").contains("°F"), "الحرارة اتحولت لـ°F",
          text(window, "metricsLabel"));
    check(text(window, "tempLabel") != celsiusTemp, "قيمة الحرارة اتغيرت",
          text(window, "tempLabel"));
    QMetaObject::invokeMethod(&window, "onWindUnitToggled");
    check(text(window, "metricsLabel").contains("mph"), "الرياح اتحولت لـmph",
          text(window, "metricsLabel"));
    QMetaObject::invokeMethod(&window, "onWindUnitToggled");
    check(text(window, "metricsLabel").contains("km/h"), "رجعت km/h تاني",
          text(window, "metricsLabel"));

    // مدينة غير موجودة بعد مدينة صحيحة
    std::printf("\n[Mock] مدينة غير صحيحة بعد مدينة صحيحة\n");
    typeCity(window, "Atlantis");
    waitFor([&]() { return visible(window, "errorBanner"); });
    pump(150);
    check(text(window, "errorBanner").contains("City not found"),
          "رسالة المدينة غير موجودة ظاهرة", text(window, "errorBanner"));
    check(text(window, "cityLabel").isEmpty(), "اسم المدينة القديم اتمسح",
          text(window, "cityLabel"));
    check(text(window, "tempLabel").isEmpty(), "الحرارة القديمة اتمسحت",
          text(window, "tempLabel"));
    check(text(window, "metricsLabel").isEmpty(), "بيانات الرياح القديمة اتمسحت",
          text(window, "metricsLabel"));
    check(window.findChildren<QLabel *>("dayName").isEmpty(), "التوقعات القديمة اتمسحت");
    check(window.findChildren<QLabel *>("hourName").isEmpty(), "الساعات القديمة اتمسحت");
    check(!visible(window, "resultsList"), "نتائج البحث القديمة اختفت");

    // خانة البحث بتتحدد عشان تكتب مكانها
    QLineEdit *edit = window.findChild<QLineEdit *>();
    check(edit->selectedText() == "Atlantis", "اسم المدينة الغلط اتحدد في خانة البحث",
          edit->selectedText());
}

// ================== اختبار الأخطاء والشبكة ==================
static void testNetworkFailure()
{
    std::printf("\n[Error] انقطاع الإنترنت / فشل الطلب\n");

    WeatherGUI window(std::make_unique<FailingWeatherService>());
    window.show();
    pump(100);

    typeCity(window, "Cairo");
    waitFor([&]() { return visible(window, "errorBanner"); });
    check(text(window, "errorBanner").contains("No internet"),
          "رسالة انقطاع الإنترنت ظاهرة", text(window, "errorBanner"));
    check(text(window, "cityLabel").isEmpty(), "مفيش بيانات قديمة معروضة");
    check(!visible(window, "loadingBar"), "شريط التحميل اختفى بعد الخطأ");
    window.grab().save("/downloads/weatherapp/docs/screenshot-error.png");
}

// ================== اختبار Open-Meteo الحقيقي ==================
static void testRealService()
{
    std::printf("\n[Open-Meteo] مدينة صحيحة (شبكة حقيقية)\n");

    WeatherGUI window;
    window.show();
    pump(100);

    typeCity(window, "Alexandria");

    // الواجهة مش بتتجمد: النداء بيرجع على طول
    QElapsedTimer timer;
    timer.start();
    QMetaObject::invokeMethod(&window, "onSearchClicked");
    const qint64 elapsed = timer.elapsed();
    check(elapsed < 100, "الواجهة مش بتتجمد أثناء التحميل",
          QString("النداء رجع في %1 ms").arg(elapsed));

    waitFor([&]() { return visible(window, "resultsList"); });
    QListWidget *realList = window.findChild<QListWidget *>("resultsList");
    if (realList && realList->isVisible()) {
        realList->setCurrentRow(0);
        QMetaObject::invokeMethod(&window, "onCityChosen");
    }
    waitFor([&]() { return !text(window, "tempLabel").isEmpty(); });
    pump(150);
    check(text(window, "cityLabel").contains("Alexandria"),
          "المدينة ظاهرة", text(window, "cityLabel"));
    check(!text(window, "tempLabel").isEmpty(), "الحرارة ظاهرة", text(window, "tempLabel"));
    check(!text(window, "conditionLabel").isEmpty(), "حالة الجو ظاهرة",
          text(window, "conditionLabel"));
    check(text(window, "metricsLabel").contains("km/h"), "سرعة الرياح ظاهرة",
          text(window, "metricsLabel"));
    check(window.findChildren<QLabel *>("dayName").size() == 5, "5 أيام من Open-Meteo",
          QString::number(window.findChildren<QLabel *>("dayName").size()));
    check(window.findChildren<QLabel *>("hourName").size() == 6, "6 ساعات من Open-Meteo",
          QString::number(window.findChildren<QLabel *>("hourName").size()));
    check(!visible(window, "loadingBar"), "شريط التحميل اختفى بعد النجاح");
    check(text(window, "statusLabel").contains("Last updated"),
          "وقت آخر تحديث ظاهر", text(window, "statusLabel"));

    window.grab().save("/downloads/weatherapp/docs/screenshot-success.png");

    std::printf("\n[Open-Meteo] مدينة غير موجودة\n");
    typeCity(window, "Zzzqqqxxx");
    waitFor([&]() { return visible(window, "errorBanner"); });
    pump(150);
    check(text(window, "errorBanner").contains("City not found"),
          "رسالة المدينة غير الموجودة", text(window, "errorBanner"));
    check(text(window, "tempLabel").isEmpty(), "البيانات القديمة اتمسحت");

    std::printf("\n[Open-Meteo] Timeout\n");
    OpenMeteoService quick;
    quick.setTimeoutMs(1);
    bool gotTimeout = false;
    QString timeoutMessage;
    quick.searchLocationsAsync("Cairo",
                               [](std::vector<Location>) {},
                               [&](std::string message, ErrorType) {
                                   gotTimeout = true;
                                   timeoutMessage = QString::fromStdString(message);
                               });
    waitFor([&]() { return gotTimeout; }, 15000);
    check(gotTimeout && timeoutMessage.contains("timed out"), "رسالة الـTimeout واضحة",
          timeoutMessage);
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    testMockService();
    testNetworkFailure();
    testRealService();

    std::printf("\n================ نتيجة الاختبارات: %d ناجح من %d ================\n",
                g_checks - g_failures, g_checks);
    return g_failures == 0 ? 0 : 1;
}
