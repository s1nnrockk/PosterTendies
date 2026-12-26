#include "TendiesArchive.h"

#include <QCoreApplication>
#include <QDebug>

int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);
    if (argc != 2) {
        qCritical().noquote() << "Usage: PosterTendiesArchiveCheck <file.tendies>";
        return 64;
    }

    TendiesArchiveInfo info;
    QString error;
    if (!TendiesArchive::inspect(QString::fromLocal8Bit(argv[1]), info, error)) {
        qCritical().noquote() << "Archive validation failed:" << error;
        return 2;
    }

    qInfo().noquote() << QString("Archive OK: %1 entries · %2 · %3 images · %4 videos · %5 plists")
        .arg(info.entryCount)
        .arg(info.format)
        .arg(info.imageCount)
        .arg(info.videoCount)
        .arg(info.plistCount);
    return 0;
}
