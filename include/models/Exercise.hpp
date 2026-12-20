#pragma once

#include <QString>
#include <QUuid>

struct Exercise
{
    QUuid id = QUuid::createUuid();

    QString name;
    QString description;

    int durationSeconds = 60;
    bool enabled = true;
};