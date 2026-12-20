#include "core/ExerciseSelector.hpp"

#include <QRandomGenerator>
#include <algorithm>

std::optional<ExerciseSelector::ExercisePair>
ExerciseSelector::selectTwo(
    const QVector<Exercise> &exercises
) const
{
    QVector<Exercise> active;

    for (const auto &exercise : exercises) {
        if (exercise.enabled) {
            active.append(exercise);
        }
    }

    const int count = active.size();

    if (count < 2) {
        return std::nullopt;
    }

    auto *random = QRandomGenerator::global();

    const int first = random->bounded(count);

    int second = random->bounded(count - 1);

    if (second >= first) {
        ++second;
    }

    return ExercisePair{
        active[first],
        active[second]
    };
}

QVector<Exercise> ExerciseSelector::select(
    const QVector<Exercise> &exercises,
    int count) const
{
    QVector<Exercise> active;

    for (const auto &exercise : exercises) {
        if (exercise.enabled) {
            active.append(exercise);
        }
    }

    if (active.isEmpty()) {
        return {};
    }

    count = qBound(1, count, active.size());

    auto *random = QRandomGenerator::global();

    for (int i = active.size() - 1; i > 0; --i) {
        const int j = random->bounded(i + 1);
        std::swap(active[i], active[j]);
    }

    active.resize(count);
    return active;
}