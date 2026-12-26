#include "TendiesArchive.h"

#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QByteArray>

namespace {
quint16 u16(const QByteArray& b, qsizetype p) {
    return quint16(quint8(b[p])) | (quint16(quint8(b[p + 1])) << 8);
}
quint32 u32(const QByteArray& b, qsizetype p) {
    return quint32(quint8(b[p])) |
        (quint32(quint8(b[p + 1])) << 8) |
        (quint32(quint8(b[p + 2])) << 16) |
        (quint32(quint8(b[p + 3])) << 24);
}
}

bool TendiesArchive::inspect(const QString& path, TendiesArchiveInfo& info, QString& error) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = "Could not open this file.";
        return false;
    }

    const qint64 fileSize = file.size();
    if (fileSize < 22) {
        error = "This file is too small to be a ZIP-based Tendies package.";
        return false;
    }

    const qint64 tailSize = qMin<qint64>(fileSize, 65557);
    if (!file.seek(fileSize - tailSize)) {
        error = "Could not read the archive directory.";
        return false;
    }
    const QByteArray tail = file.read(tailSize);
    const QByteArray eocdSignature = QByteArray::fromHex("504b0506");
    const qsizetype eocd = tail.lastIndexOf(eocdSignature);
    if (eocd < 0 || eocd + 22 > tail.size()) {
        error = "ZIP end-of-directory record was not found. The file may be damaged or use an unsupported archive format.";
        return false;
    }

    const quint16 diskNumber = u16(tail, eocd + 4);
    const quint16 directoryDisk = u16(tail, eocd + 6);
    const quint16 entriesOnDisk = u16(tail, eocd + 8);
    const quint16 entryCount = u16(tail, eocd + 10);
    const quint32 directorySize = u32(tail, eocd + 12);
    const quint32 directoryOffset = u32(tail, eocd + 16);
    const qint64 eocdAbsolute = fileSize - tailSize + eocd;

    if (diskNumber != 0 || directoryDisk != 0 || entriesOnDisk != entryCount) {
        error = "Multi-disk ZIP archives are not supported.";
        return false;
    }
    if (entryCount == 0xffff || directorySize == 0xffffffffu || directoryOffset == 0xffffffffu) {
        error = "ZIP64 packages are not supported by this preview build.";
        return false;
    }
    if (entryCount > 50000 || quint64(directoryOffset) + directorySize > quint64(eocdAbsolute)) {
        error = "The archive directory contains invalid or unsupported size values.";
        return false;
    }
    if (!file.seek(directoryOffset)) {
        error = "Could not seek to the archive directory.";
        return false;
    }

    info = {};
    info.fileName = QFileInfo(path).fileName();
    QSet<QString> rootSet;
    QSet<QString> descriptorSet;
    quint64 countedCompressed = 0;
    quint64 countedUncompressed = 0;

    for (quint32 i = 0; i < entryCount; ++i) {
        const QByteArray header = file.read(46);
        if (header.size() != 46 || u32(header, 0) != 0x02014b50u) {
            error = "The archive directory is incomplete or contains an invalid entry.";
            return false;
        }

        const quint16 flags = u16(header, 8);
        const quint32 compressed = u32(header, 20);
        const quint32 uncompressed = u32(header, 24);
        if (compressed == 0xffffffffu || uncompressed == 0xffffffffu) {
            error = "This archive uses ZIP64 entry sizes, which are not supported by this preview build.";
            return false;
        }
        const quint16 nameLength = u16(header, 28);
        const quint16 extraLength = u16(header, 30);
        const quint16 commentLength = u16(header, 32);
        const QByteArray nameBytes = file.read(nameLength);
        if (nameBytes.size() != nameLength) {
            error = "An archive entry has an incomplete file name.";
            return false;
        }
        if (!file.seek(file.pos() + extraLength + commentLength)) {
            error = "An archive entry has invalid metadata lengths.";
            return false;
        }

        const QString entryName = (flags & (1u << 11))
            ? QString::fromUtf8(nameBytes)
            : QString::fromLocal8Bit(nameBytes);
        if (entryName.isEmpty()) continue;

        const QString cleanName = entryName;
        const QString firstPart = cleanName.section('/', 0, 0);
        const QString lowerName = cleanName.toLower();
        for (const QString& prefix : {QStringLiteral("descriptors/"), QStringLiteral("descriptor/")}) {
            const qsizetype marker = lowerName.indexOf(prefix);
            if (marker >= 0) {
                const QString remainder = cleanName.mid(marker + prefix.size());
                const QString descriptorId = remainder.section('/', 0, 0);
                if (!descriptorId.isEmpty()) descriptorSet.insert(descriptorId);
                break;
            }
        }
        if (!firstPart.isEmpty()) rootSet.insert(firstPart);
        countedCompressed += compressed;
        countedUncompressed += uncompressed;
        const QString extension = QFileInfo(cleanName).suffix().toLower();
        if (extension == "png" || extension == "jpg" || extension == "jpeg" ||
            extension == "heic" || extension == "heif" || extension == "webp")
            ++info.imageCount;
        else if (extension == "mov" || extension == "mp4" || extension == "m4v")
            ++info.videoCount;
        else if (extension == "plist")
            ++info.plistCount;
        if (info.previewEntries.size() < 250)
            info.previewEntries.append(cleanName);
    }

    info.entryCount = entryCount;
    info.compressedBytes = countedCompressed;
    info.uncompressedBytes = countedUncompressed;
    info.roots = rootSet.values();
    info.descriptorCount = descriptorSet.size();
    info.roots.sort(Qt::CaseInsensitive);

    if (info.roots.contains("container", Qt::CaseInsensitive))
        info.format = "Container package";
    else if (info.roots.contains("descriptor", Qt::CaseInsensitive) ||
             info.roots.contains("descriptors", Qt::CaseInsensitive))
        info.format = "Descriptor package";
    else
        info.format = "ZIP archive · package layout not recognized";

    return true;
}
