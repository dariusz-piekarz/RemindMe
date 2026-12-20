#include "core/ScheduleManager.hpp"

#include <algorithm>

void ScheduleManager::addEntry(const ScheduleEntry &entry)
{
    m_entries.append(entry);
}

bool ScheduleManager::updateEntry(const ScheduleEntry &entry)
{
    for (auto &existing : m_entries) {
        if (existing.id == entry.id) {
            existing = entry;
            return true;
        }
    }

    return false;
}

bool ScheduleManager::removeEntry(const QUuid &id)
{
    const auto oldSize = m_entries.size();

    m_entries.erase(
        std::remove_if(
            m_entries.begin(),
            m_entries.end(),
            [&id](const ScheduleEntry &entry) {
                return entry.id == id;
            }
        ),
        m_entries.end()
    );

    return m_entries.size() != oldSize;
}

bool ScheduleManager::setEnabled(const QUuid &id, bool enabled)
{
    for (auto &entry : m_entries) {
        if (entry.id == id) {
            entry.enabled = enabled;
            return true;
        }
    }

    return false;
}

const QVector<ScheduleEntry> &
ScheduleManager::entries() const noexcept
{
    return m_entries;
}

const ScheduleEntry *
ScheduleManager::entryForId(const QUuid &id) const
{
    for (const auto &entry : m_entries) {
        if (entry.id == id) {
            return &entry;
        }
    }

    return nullptr;
}
