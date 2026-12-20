#pragma once

#include <QString>
#include <QUuid>

struct PortalSource
{
    QUuid id = QUuid::createUuid();
    QString name;
    QString url;
    QString searchPhrase;
    QString category;
    bool enabled = true;
};
