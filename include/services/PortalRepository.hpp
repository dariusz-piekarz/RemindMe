#pragma once

#include "models/PortalSource.hpp"

#include <QString>
#include <QVector>

class PortalRepository final
{
public:
    PortalRepository();

    [[nodiscard]]
    QVector<PortalSource> load() const;

    [[nodiscard]]
    bool save(const QVector<PortalSource> &sources) const;

private:
    QString m_filePath;
};
