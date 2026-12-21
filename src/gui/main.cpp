#include "screens/MainWindow.hpp"
#include <QApplication>
#include <QFile>
#include <QDir>
#include <QIcon>
#include <QFontDatabase>
#include <QTimer>

// Migrate legacy appearance settings and load the theme and font before showing the main window.
int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setApplicationDisplayName("StudentLifeSimulator");
    app.setWindowIcon(QIcon(":/theme/StudentLifeSimulator.ico"));
    // Earlier releases stored the appearance settings beside the old executable.
    const QDir directory(QCoreApplication::applicationDirPath());
    const auto newSettings = QCoreApplication::applicationFilePath() + ".appearance.ini";
    // Migrate previous settings only when the new settings file is absent.
    if (!QFile::exists(newSettings)) {
#ifdef Q_OS_WIN
        const QString suffix = ".exe.appearance.ini";
#else
        const QString suffix = ".appearance.ini";
#endif
        for (const QString& name : QStringList{"Student Life Simulator", "cairo_life"}) {
            if (QFile::copy(directory.filePath(name + suffix), newSettings))
                break;
        }
    }

    const int font = QFontDatabase::addApplicationFont(":/theme/WorkSans-Regular.ttf");
    QFile theme(":/theme/night.qss");
    if (font < 0 || !theme.open(QIODevice::ReadOnly))
        return 1;
    app.setFont(QFont(QFontDatabase::applicationFontFamilies(font).first(), 10));
    app.setStyleSheet(QString::fromUtf8(theme.readAll()));
    MainWindow window;
    window.show();
    if (app.arguments().contains("--smoke-test"))
        QTimer::singleShot(150, &app, &QApplication::quit);
    return app.exec();
}
