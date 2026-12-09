#include "WeatherGUI.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    WeatherGUI window;
    window.show();

    return app.exec();
}

