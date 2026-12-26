#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

struct TendiesArchiveInfo {
    QString fileName;
    QString format;
    quint32 entryCount = 0;
    quint64 uncompressedBytes = 0;
    quint64 compressedBytes = 0;
    quint32 imageCount = 0;
    quint32 videoCount = 0;
    quint32 plistCount = 0;
    quint32 descriptorCount = 0;
    QStringList roots;
    QStringList previewEntries;
};

class TendiesArchive final {
public:
    static bool inspect(const QString& path, TendiesArchiveInfo& info, QString& error);
};
