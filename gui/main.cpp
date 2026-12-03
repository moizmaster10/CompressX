#include <QApplication>
#include <QTimer>

#include "gui/main_window.hpp"
#include "gui/theme.hpp"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setStyleSheet(compressx::gui::dark_stylesheet());

    compressx::gui::MainWindow win;
    win.show();

    if (argc > 1 && QString(argv[1]) == "--smoke") {
        QTimer::singleShot(100, &app, &QApplication::quit);
    }
    return app.exec();
}
