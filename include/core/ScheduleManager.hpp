#pragma once

#include "models/ScheduleEntry.hpp"

#include <QVector>

class ScheduleManager final
{
public:
    void addEntry(const ScheduleEntry &entry);
    bool updateEntry(const ScheduleEntry &entry);
    bool removeEntry(const QUuid &id);
    bool setEnabled(const QUuid &id, bool enabled);

    [[nodiscard]]
    const QVector<ScheduleEntry> &entries() const noexcept;

    [[nodiscard]]
    const ScheduleEntry *entryForId(const QUuid &id) const;

private:
    QVector<ScheduleEntry> m_entries;
};
