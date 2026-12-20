#pragma once

#include "models/ScheduleEntry.hpp"

#include <QString>
#include <QVector>

class ScheduleRepository final
{
public:
    ScheduleRepository();

    [[nodiscard]]
    QVector<ScheduleEntry> load() const;

    [[nodiscard]]
    bool save(const QVector<ScheduleEntry> &entries) const;

    [[nodiscard]]
    QString filePath() const;

private:
    QString m_filePath;
};
