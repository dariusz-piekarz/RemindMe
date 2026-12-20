#pragma once

#include "models/TravelTrip.hpp"

#include <QString>
#include <QVector>

class TravelRepository final
{
public:
    TravelRepository();

    [[nodiscard]]
    QVector<TravelTrip> load() const;

    [[nodiscard]]
    bool save(const QVector<TravelTrip> &trips) const;

private:
    QString m_filePath;
};
