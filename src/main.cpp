#include "MainWindow.h"
#include "TendiesArchive.h"

#include <QApplication>
#include <QByteArray>
#include <QFont>
#include <cstdio>
#include <cstring>

int main(int argc, char* argv[]) {
    if (argc == 3 && std::strcmp(argv[1], "--validate-archive") == 0) {
        TendiesArchiveInfo info;
        QString error;
        if (!TendiesArchive::inspect(QString::fromLocal8Bit(argv[2]), info, error)) {
            const QByteArray message = error.toLocal8Bit();
            std::fprintf(stderr, "Archive validation failed: %s\n", message.constData());
            return 2;
        }
        std::printf("Archive OK: %u entries, layout: %s\n",
            info.entryCount, info.format.toLocal8Bit().constData());
        return 0;
    }

    QApplication app(argc, argv);
    QApplication::setApplicationName("PosterTendies");
    QApplication::setOrganizationName("s1nnrockk");
    QApplication::setApplicationVersion("0.3.0");
    QApplication::setStyle("Fusion");
    app.setFont(QFont("Segoe UI", 10));
    MainWindow window;
    window.show();
    return app.exec();
}
