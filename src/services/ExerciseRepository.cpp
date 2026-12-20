#include "services/ExerciseRepository.hpp"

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

ExerciseRepository::ExerciseRepository()
{
    const QString directory =
        QStandardPaths::writableLocation(
            QStandardPaths::AppLocalDataLocation
        );

    m_filePath = directory + "/exercises.json";
}

QString ExerciseRepository::filePath() const
{
    return m_filePath;
}

QVector<Exercise> ExerciseRepository::load() const
{
    QVector<Exercise> exercises;

    QFile file(m_filePath);

    if (!file.exists()) {
        return exercises;
    }

    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Nie można otworzyć pliku:"
                   << m_filePath;
        return exercises;
    }

    QJsonParseError parseError;

    const QJsonDocument document =
        QJsonDocument::fromJson(
            file.readAll(),
            &parseError
        );

    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "Błąd JSON:"
                   << parseError.errorString();
        return exercises;
    }

    if (!document.isArray()) {
        qWarning() << "Niepoprawna struktura JSON.";
        return exercises;
    }

    const QJsonArray array = document.array();

    for (const auto &value : array) {
        if (!value.isObject()) {
            continue;
        }

        const QJsonObject object = value.toObject();

        Exercise exercise;

        exercise.id = QUuid(
            object.value("id").toString()
        );

        exercise.name =
            object.value("name").toString();

        exercise.description =
            object.value("description").toString();

        exercise.durationSeconds =
            object.value("durationSeconds").toInt(60);

        exercise.enabled =
            object.value("enabled").toBool(true);

        if (exercise.id.isNull() ||
            exercise.name.trimmed().isEmpty()) {
            continue;
        }

        exercises.append(exercise);
    }

    return exercises;
}

bool ExerciseRepository::save(
    const QVector<Exercise> &exercises) const
{
    const QFileInfo info(m_filePath);

    QDir directory;

    if (!directory.mkpath(info.absolutePath())) {
        qWarning() << "Nie można utworzyć katalogu danych.";
        return false;
    }

    QJsonArray array;

    for (const auto &exercise : exercises) {
        QJsonObject object;

        object["id"] = exercise.id.toString();
        object["name"] = exercise.name;
        object["description"] = exercise.description;
        object["durationSeconds"] =
            exercise.durationSeconds;
        object["enabled"] = exercise.enabled;

        array.append(object);
    }

    const QJsonDocument document(array);

    QSaveFile file(m_filePath);

    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "Nie można zapisać pliku:"
                   << m_filePath;
        return false;
    }

    const QByteArray data =
        document.toJson(QJsonDocument::Indented);

    if (file.write(data) != data.size()) {
        qWarning() << "Błąd zapisu danych.";
        file.cancelWriting();
        return false;
    }

    if (!file.commit()) {
        qWarning() << "Nie udało się zatwierdzić zapisu.";
        return false;
    }

    return true;
}