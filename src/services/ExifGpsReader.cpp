#include "services/ExifGpsReader.hpp"

#include <QFile>

namespace {

quint16 read16(
    const QByteArray &data,
    int offset,
    bool littleEndian)
{
    if (offset < 0 || offset + 2 > data.size()) {
        return 0;
    }

    const auto first =
        static_cast<quint8>(data[offset]);
    const auto second =
        static_cast<quint8>(data[offset + 1]);

    return littleEndian
        ? static_cast<quint16>(first | second << 8)
        : static_cast<quint16>(first << 8 | second);
}

quint32 read32(
    const QByteArray &data,
    int offset,
    bool littleEndian)
{
    if (offset < 0 || offset + 4 > data.size()) {
        return 0;
    }

    const auto a =
        static_cast<quint32>(
            static_cast<quint8>(data[offset])
        );
    const auto b =
        static_cast<quint32>(
            static_cast<quint8>(data[offset + 1])
        );
    const auto c =
        static_cast<quint32>(
            static_cast<quint8>(data[offset + 2])
        );
    const auto d =
        static_cast<quint32>(
            static_cast<quint8>(data[offset + 3])
        );

    return littleEndian
        ? a | b << 8 | c << 16 | d << 24
        : a << 24 | b << 16 | c << 8 | d;
}

double readRational(
    const QByteArray &data,
    int offset,
    bool littleEndian)
{
    const quint32 numerator =
        read32(data, offset, littleEndian);
    const quint32 denominator =
        read32(data, offset + 4, littleEndian);

    if (denominator == 0) {
        return 0.0;
    }

    return static_cast<double>(numerator) /
           static_cast<double>(denominator);
}

struct IfdEntry
{
    quint16 tag = 0;
    quint16 type = 0;
    quint32 count = 0;
    int valueOffset = 0;
    int entryOffset = 0;
};

std::optional<IfdEntry> findEntry(
    const QByteArray &data,
    int tiffOffset,
    int ifdOffset,
    quint16 wantedTag,
    bool littleEndian)
{
    const int ifdStart = tiffOffset + ifdOffset;

    if (ifdStart < 0 || ifdStart + 2 > data.size()) {
        return std::nullopt;
    }

    const quint16 count =
        read16(data, ifdStart, littleEndian);

    for (quint16 i = 0; i < count; ++i) {
        const int entryOffset =
            ifdStart + 2 + i * 12;

        if (entryOffset + 12 > data.size()) {
            break;
        }

        IfdEntry entry;
        entry.tag =
            read16(data, entryOffset, littleEndian);
        entry.type =
            read16(data, entryOffset + 2, littleEndian);
        entry.count =
            read32(data, entryOffset + 4, littleEndian);
        entry.valueOffset =
            read32(data, entryOffset + 8, littleEndian);
        entry.entryOffset = entryOffset;

        if (entry.tag == wantedTag) {
            return entry;
        }
    }

    return std::nullopt;
}

std::optional<double> readCoordinate(
    const QByteArray &data,
    int tiffOffset,
    int gpsIfdOffset,
    quint16 coordinateTag,
    quint16 refTag,
    bool littleEndian)
{
    const auto coordinate =
        findEntry(
            data,
            tiffOffset,
            gpsIfdOffset,
            coordinateTag,
            littleEndian
        );

    const auto reference =
        findEntry(
            data,
            tiffOffset,
            gpsIfdOffset,
            refTag,
            littleEndian
        );

    if (!coordinate || !reference) {
        return std::nullopt;
    }

    const int coordinateArrayOffset =
        tiffOffset + coordinate->valueOffset;

    if (coordinateArrayOffset + 24 > data.size()) {
        return std::nullopt;
    }

    const double degrees =
        readRational(
            data,
            coordinateArrayOffset,
            littleEndian
        );
    const double minutes =
        readRational(
            data,
            coordinateArrayOffset + 8,
            littleEndian
        );
    const double seconds =
        readRational(
            data,
            coordinateArrayOffset + 16,
            littleEndian
        );

    double value =
        degrees + minutes / 60.0 + seconds / 3600.0;

    const int refValueOffset =
        reference->entryOffset + 8;

    if (refValueOffset >= data.size()) {
        return std::nullopt;
    }

    const char ref =
        data[refValueOffset];

    if (ref == 'S' || ref == 'W') {
        value = -value;
    }

    return value;
}

}

std::optional<QPointF> ExifGpsReader::read(
    const QString &filePath)
{
    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly)) {
        return std::nullopt;
    }

    const QByteArray data = file.readAll();
    const int exifPosition =
        data.indexOf("Exif\0\0");

    if (exifPosition < 0) {
        return std::nullopt;
    }

    const int tiffOffset =
        exifPosition + 6;

    if (tiffOffset + 8 > data.size()) {
        return std::nullopt;
    }

    const QByteArray byteOrder =
        data.mid(tiffOffset, 2);

    if (byteOrder != "II" &&
        byteOrder != "MM") {
        return std::nullopt;
    }

    const bool littleEndian =
        byteOrder == "II";

    const quint16 magic =
        read16(data, tiffOffset + 2, littleEndian);

    if (magic != 42) {
        return std::nullopt;
    }

    const int ifd0Offset =
        read32(data, tiffOffset + 4, littleEndian);

    const auto gpsPointer =
        findEntry(
            data,
            tiffOffset,
            ifd0Offset,
            0x8825,
            littleEndian
        );

    if (!gpsPointer) {
        return std::nullopt;
    }

    const int gpsIfdOffset =
        gpsPointer->valueOffset;

    const auto latitude =
        readCoordinate(
            data,
            tiffOffset,
            gpsIfdOffset,
            2,
            1,
            littleEndian
        );

    const auto longitude =
        readCoordinate(
            data,
            tiffOffset,
            gpsIfdOffset,
            4,
            3,
            littleEndian
        );

    if (!latitude || !longitude) {
        return std::nullopt;
    }

    return QPointF(*longitude, *latitude);
}
