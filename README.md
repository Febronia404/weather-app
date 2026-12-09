<h1 align="center">Weather App</h1>

<p align="center"><em>تطبيق طقس صغير على ويندوز: تكتبي اسم المدينة، تشوفي الجو الحالي، والـ5 أيام الجاية، والطقس ساعة بساعة.</em></p>

![الجو الحالي](docs/screenshot-success.png)

## ليه عملته

كان مشروع مادة الـOOP: المطلوب تطبيق سطح مكتب للطقس، بكود C++ منظّم بالكلاسات والوراثة. بدل ما يبقى تطبيق بيتاع داتا ثابتة، خليته بيكلم Open-Meteo الحقيقي (مجاني ومش محتاج API key)، فبقى بيفتح على المدينة بتاعتي ويجيب الجو الفعلي.

## بتعمل إيه

- **بحث عن مدينة**: تكتبي الاسم، تطلعلك لستة بالمدن المطابقة ومعاها البلد (`Cairo, Egypt` / `Cairo, United States`) وتختاري اللي تقصديها.
- **الجو الحالي**: الحرارة، حالة الجو، الرطوبة، سرعة الرياح، وإحساس الحرارة.
- **5-Day Forecast**: أعلى وأقل حرارة لكل يوم، ومعاها شريط بيوضح مدى الحرارة بالنسبة للأسبوع.
- **ساعة بساعة**: 6 ساعات جاية، وأول عمود مكتوب عليه `Now`، وكل التوقيتات بتوقيت المدينة نفسها.
- **تبديل الوحدات**: °C/°F، و km/h/mph.
- **مدينة غلط**: رسالة حمراء واضحة، وكل بيانات المدينة القديمة تتمسح على طول.
- **الواجهة مش بتتجمد**: كل الطلبات Asynchronous، وفيه شريط تحميل وقت الجلب، ورسائل واضحة لو النت قطع أو الطلب خد وقت.

## صور

مدينة ليها أكتر من نتيجة:

![قائمة المدن](docs/screenshot-city-list.png)

مدينة غير موجودة (والبيانات القديمة اتمسحت):

![رسالة الخطأ](docs/screenshot-error.png)

## إزاي اتبنى

C++17 مع Qt 6 (Widgets + Network)، والمشروع كله على CMake.

| الملف | بيعمل إيه |
| --- | --- |
| `weathercore.h` | الموديل: `Location`, `CurrentWeather`, `ForecastDay`, `HourlyWeather`, `UnitConverter`, والـ`WeatherService` المجردة |
| `MockWeatherService.h` | خدمة وهمية ببيانات ثابتة، بتشتغل من غير نت (للتجربة والاختبار) |
| `OpenMeteoService.h/.cpp` | الخدمة الحقيقية: طلبات Async لـOpen-Meteo، Timeout، وقراءة الـJSON |
| `WeatherGUI.h/.cpp` | الواجهة: البحث، القائمة، العرض، الوحدات، وحالات التحميل والخطأ |
| `main.cpp` | نقطة البداية |
| `tests/test_weatherapp.cpp` | برنامج اختبار بيغطي حالات البحث والأخطاء والوحدات |
| `docs/` | صور الشاشات والـUML |

### الـOOP في سطور

- `WeatherService` كلاس مجرد (abstract) فيه العمليات الأساسية `searchLocations` و`getCurrentWeather` و`getForecast` و`getHourly`، وكلها `pure virtual`، ومعاها نسخ Async بتنفيذ افتراضي.
- `OpenMeteoService` و`MockWeatherService` بيورثوا منه ويحققوا نفس العمليات بطريقتين مختلفتين — ده الـpolymorphism: الواجهة بتكلم `WeatherService` ومش عارفة مين اللي بينفذ.
- البيانات في كلاسات مستقلة (`Location`, `CurrentWeather`, `ForecastDay`, `HourlyWeather`) وكلها `private` مع getters — encapsulation.
- `WeatherException` وارث من `std::runtime_error` وشايل نوع الخطأ (`ErrorType`)، فالواجهة بتفرّق بين "مدينة مش موجودة" و"النت قطع".
- `UnitConverter` كلاس بستاتيك methods لتحويل الوحدات.

الرسم الكامل: [docs/uml-final.png](docs/uml-final.png) (وفيه [نسخة PDF](docs/uml-final.pdf) للتكبير والطباعة).

## إزاي تفتحيه وتشغليه

1. نزّلي المشروع (Code ← Download ZIP) وفكّيه.
2. افتحي Qt Creator ← **File ← Open File or Project** ← اختاري `CMakeLists.txt`.
3. اختاري الـKit: **Desktop Qt 6.12.1 MinGW 64-bit**، وبعدها **Configure Project**.
4. دوسي على المثلث الأخضر (Run). التطبيق بيفتح على مدينة افتراضية، وغيّريها من خانة البحث.

من غير Qt Creator:

```
cmake -S . -B build
cmake --build build
```

### الاختبارات (اختياري)

```
cmake -S . -B build -DWEATHERAPP_BUILD_TESTS=ON
cmake --build build
./build/WeatherAppTests
```

## حاجات لازم تعرفيها

- التطبيق محتاج إنترنت عشان يجيب البيانات؛ من غير نت بيطلع رسالة واضحة ومش بيعرض داتا قديمة.
- البيانات من [Open-Meteo](https://open-meteo.com/) — مجاني ومفتوح، ومش محتاج مفتاح.
- `MockWeatherService` مش مستخدم في التطبيق نفسه، موجود للعرض في الورقة والاختبارات.

## مين ورا ده

طالبة سنة تانية ذكاء اصطناعي، بحب أعمل أدوات صغيرة لنفسي بدل ما أستنى حد يعملها. ده واحد منهم.
