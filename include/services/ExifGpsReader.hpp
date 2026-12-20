#pragma once

#include <QPointF>
#include <QString>

#include <optional>

class ExifGpsReader final
{
public:
    [[nodiscard]]
    static std::optional<QPointF> read(
        const QString &filePath
    );
};
