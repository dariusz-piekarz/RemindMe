#include "core/ExerciseManager.hpp"

#include <algorithm>

void ExerciseManager::addExercise(const Exercise &exercise)
{
    m_exercises.append(exercise);
}

bool ExerciseManager::removeExercise(const QUuid &id)
{
    const auto oldSize = m_exercises.size();

    m_exercises.erase(
        std::remove_if(
            m_exercises.begin(),
            m_exercises.end(),
            [&id](const Exercise &exercise) {
                return exercise.id == id;
            }
        ),
        m_exercises.end()
    );

    return m_exercises.size() != oldSize;
}

const QVector<Exercise> &
ExerciseManager::exercises() const noexcept
{
    return m_exercises;
}

QVector<Exercise> ExerciseManager::activeExercises() const
{
    QVector<Exercise> result;

    for (const auto &exercise : m_exercises) {
        if (exercise.enabled) {
            result.append(exercise);
        }
    }

    return result;
}


bool ExerciseManager::setExerciseEnabled(
    const QUuid &id,
    bool enabled)
{
    for (auto &exercise : m_exercises) {
        if (exercise.id == id) {
            exercise.enabled = enabled;
            return true;
        }
    }

    return false;
}

bool ExerciseManager::updateExercise(
    const Exercise &exercise)
{
    for (auto &existing : m_exercises) {
        if (existing.id == exercise.id) {
            existing = exercise;
            return true;
        }
    }

    return false;
}