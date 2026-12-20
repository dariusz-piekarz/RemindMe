#pragma once

#include "models/TravelTrip.hpp"

#include <QMap>
#include <QVector>

class TravelManager final
{
public:
    void addTrip(const TravelTrip &trip);
    bool updateTrip(const TravelTrip &trip);
    bool removeTrip(const QUuid &id);

    [[nodiscard]]
    const QVector<TravelTrip> &trips() const noexcept;

    [[nodiscard]]
    const TravelTrip *tripForId(const QUuid &id) const;

    bool addPhoto(const QUuid &tripId, const TravelPhoto &photo);
    bool updatePhoto(
        const QUuid &tripId,
        const TravelPhoto &photo
    );
    bool removePhoto(const QUuid &tripId, const QUuid &photoId);

    bool addExpense(
        const QUuid &tripId,
        const TravelExpense &expense
    );
    bool updateExpense(
        const QUuid &tripId,
        const TravelExpense &expense
    );
    bool removeExpense(
        const QUuid &tripId,
        const QUuid &expenseId
    );

    bool addNote(const QUuid &tripId, const TravelNote &note);
    bool removeNote(const QUuid &tripId, const QUuid &noteId);

    [[nodiscard]]
    QMap<QString, double> totalsForTrip(const QUuid &tripId) const;

    [[nodiscard]]
    QMap<QString, double> totalsForMonth(
        int year,
        int month
    ) const;

    [[nodiscard]]
    QMap<QString, double> totalsForYear(int year) const;

private:
    QVector<TravelTrip> m_trips;
};
