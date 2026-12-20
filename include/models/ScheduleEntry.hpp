#pragma once

#include <QDateTime>
#include <QColor>
#include <QString>
#include <QUuid>

struct ScheduleEntry
{
    QUuid id = QUuid::createUuid();
    QString title;
    QString note;
    QDateTime dateTime;
    QColor color = QColor("#60CDFF");
    bool enabled = true;
};
