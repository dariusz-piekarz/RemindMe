#pragma once

#include "models/PortalSource.hpp"

#include <QVector>

class PortalManager final
{
public:
    void addSource(const PortalSource &source);
    bool updateSource(const PortalSource &source);
    bool removeSource(const QUuid &id);

    [[nodiscard]]
    const QVector<PortalSource> &sources() const noexcept;

    [[nodiscard]]
    const PortalSource *sourceForId(const QUuid &id) const;

private:
    QVector<PortalSource> m_sources;
};
