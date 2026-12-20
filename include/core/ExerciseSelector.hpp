#pragma once

#include "models/Exercise.hpp"

#include <QVector>
#include <optional>
#include <utility>

class ExerciseSelector final
{
public:
    using ExercisePair = std::pair<Exercise, Exercise>;

    [[nodiscard]]
    std::optional<ExercisePair> selectTwo(
        const QVector<Exercise> &exercises
    ) const;

    [[nodiscard]]
    QVector<Exercise> select(
        const QVector<Exercise> &exercises,
        int count
    ) const;
};