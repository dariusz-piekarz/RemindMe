#include "services/PortalRepository.hpp"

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

PortalRepository::PortalRepository()
{
    const QString directory =
        QStandardPaths::writableLocation(
            QStandardPaths::AppLocalDataLocation
        );

    m_filePath = directory + "/portals.json";
}

QVector<PortalSource> PortalRepository::load() const
{
    QVector<PortalSource> sources;
    QFile file(m_filePath);

    if (!file.exists()) {
        return sources;
    }

    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Nie można otworzyć portali:"
                   << m_filePath;
        return sources;
    }

    QJsonParseError parseError;
    const QJsonDocument document =
        QJsonDocument::fromJson(file.readAll(), &parseError);

    if (parseError.error != QJsonParseError::NoError ||
        !document.isArray()) {
        qWarning() << "Niepoprawny plik portali:"
                   << parseError.errorString();
        return sources;
    }

    for (const auto &value : document.array()) {
        if (!value.isObject()) {
            continue;
        }

        const QJsonObject object = value.toObject();
        PortalSource source;

        source.id = QUuid(object.value("id").toString());
        source.name = object.value("name").toString();
        source.url = object.value("url").toString();
        source.searchPhrase =
            object.value("searchPhrase").toString();
        source.category =
            object.value("category").toString("Inne");
        source.enabled =
            object.value("enabled").toBool(true);

        if (source.id.isNull() ||
            source.name.trimmed().isEmpty() ||
            source.url.trimmed().isEmpty()) {
            continue;
        }

        sources.append(source);
    }

    return sources;
}

bool PortalRepository::save(
    const QVector<PortalSource> &sources) const
{
    const QFileInfo info(m_filePath);
    QDir directory;

    if (!directory.mkpath(info.absolutePath())) {
        qWarning() << "Nie można utworzyć katalogu portali.";
        return false;
    }

    QJsonArray array;

    for (const auto &source : sources) {
        QJsonObject object;
        object["id"] = source.id.toString();
        object["name"] = source.name;
        object["url"] = source.url;
        object["searchPhrase"] = source.searchPhrase;
        object["category"] = source.category;
        object["enabled"] = source.enabled;
        array.append(object);
    }

    QSaveFile file(m_filePath);

    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "Nie można zapisać portali:"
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
