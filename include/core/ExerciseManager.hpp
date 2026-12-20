#pragma once

#include "models/Exercise.hpp"

#include <QVector>
#include <QUuid>

class ExerciseManager final
{
public:
    void addExercise(const Exercise &exercise);

    bool removeExercise(const QUuid &id);

    [[nodiscard]]
    const QVector<Exercise> &exercises() const noexcept;

    [[nodiscard]]
    QVector<Exercise> activeExercises() const;

    bool setExerciseEnabled(const QUuid &id, bool enabled);

    bool updateExercise(const Exercise &exercise);


private:
    QVector<Exercise> m_exercises;
};