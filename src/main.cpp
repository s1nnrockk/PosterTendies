#include "MainWindow.h"
#include <QApplication>
#include <QFont>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("PosterTendies");
    QApplication::setOrganizationName("s1nnrockk");
    QApplication::setApplicationVersion("0.4.0");
    QApplication::setStyle("Fusion");
    app.setFont(QFont("Segoe UI", 10));
    MainWindow window;
    window.show();
    return app.exec();
}
