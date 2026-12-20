#include "core/PortalManager.hpp"

#include <algorithm>

void PortalManager::addSource(const PortalSource &source)
{
    m_sources.append(source);
}

bool PortalManager::updateSource(const PortalSource &source)
{
    for (auto &existing : m_sources) {
        if (existing.id == source.id) {
            existing = source;
            return true;
        }
    }

    return false;
}

bool PortalManager::removeSource(const QUuid &id)
{
    const auto oldSize = m_sources.size();

    m_sources.erase(
        std::remove_if(
            m_sources.begin(),
            m_sources.end(),
            [&id](const PortalSource &source) {
                return source.id == id;
            }
        ),
        m_sources.end()
    );

    return m_sources.size() != oldSize;
}

const QVector<PortalSource> &
PortalManager::sources() const noexcept
{
    return m_sources;
}

const PortalSource *
PortalManager::sourceForId(const QUuid &id) const
{
    for (const auto &source : m_sources) {
        if (source.id == id) {
            return &source;
        }
    }

    return nullptr;
}
