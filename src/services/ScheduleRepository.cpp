#include "services/ScheduleRepository.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QStandardPaths>
#include <QDebug>

ScheduleRepository::ScheduleRepository()
{
    const QString directory =
        QStandardPaths::writableLocation(
            QStandardPaths::AppLocalDataLocation
        );

    m_filePath = directory + "/schedule.json";
}

QString ScheduleRepository::filePath() const
{
    return m_filePath;
}

QVector<ScheduleEntry> ScheduleRepository::load() const
{
    QVector<ScheduleEntry> entries;
    QFile file(m_filePath);

    if (!file.exists()) {
        return entries;
    }

    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Nie można otworzyć harmonogramu:"
                   << m_filePath;
        return entries;
    }

    QJsonParseError parseError;
    const QJsonDocument document =
        QJsonDocument::fromJson(file.readAll(), &parseError);

    if (parseError.error != QJsonParseError::NoError ||
        !document.isArray()) {
        qWarning() << "Niepoprawny plik harmonogramu:"
                   << parseError.errorString();
        return entries;
    }

    for (const auto &value : document.array()) {
        if (!value.isObject()) {
            continue;
        }

        const QJsonObject object = value.toObject();
        ScheduleEntry entry;

        entry.id = QUuid(object.value("id").toString());
        entry.title = object.value("title").toString();
        entry.note = object.value("note").toString();
        entry.dateTime = QDateTime::fromString(
            object.value("dateTime").toString(),
            Qt::ISODate
        );
        entry.color =
            QColor(object.value("color").toString("#60CDFF"));
        entry.enabled = object.value("enabled").toBool(true);

        if (entry.id.isNull() ||
            entry.title.trimmed().isEmpty() ||
            !entry.dateTime.isValid()) {
            continue;
        }

        entries.append(entry);
    }

    return entries;
}

bool ScheduleRepository::save(
    const QVector<ScheduleEntry> &entries) const
{
    const QFileInfo info(m_filePath);
    QDir directory;

    if (!directory.mkpath(info.absolutePath())) {
        qWarning() << "Nie można utworzyć katalogu harmonogramu.";
        return false;
    }

    QJsonArray array;

    for (const auto &entry : entries) {
        QJsonObject object;
        object["id"] = entry.id.toString();
        object["title"] = entry.title;
        object["note"] = entry.note;
        object["dateTime"] = entry.dateTime.toString(Qt::ISODate);
        object["color"] = entry.color.name();
        object["enabled"] = entry.enabled;
        array.append(object);
    }

    QSaveFile file(m_filePath);

    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "Nie można zapisać harmonogramu:"
                   << m_filePath;
        return false;
    }

    const QByteArray data =
        QJsonDocument(array).toJson(QJsonDocument::Indented);

    if (file.write(data) != data.size()) {
        file.cancelWriting();
        return false;
    }

    return file.commit();
}
