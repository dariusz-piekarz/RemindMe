#pragma once

#include "models/Exercise.hpp"

#include <QString>
#include <QVector>

class ExerciseRepository final
{
public:
    ExerciseRepository();

    [[nodiscard]]
    QVector<Exercise> load() const;

    [[nodiscard]]
    bool save(const QVector<Exercise> &exercises) const;

    [[nodiscard]]
    QString filePath() const;

private:
    QString m_filePath;
};