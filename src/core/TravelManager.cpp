#include "core/TravelManager.hpp"

#include <algorithm>

namespace {

TravelTrip *findTrip(
    QVector<TravelTrip> &trips,
    const QUuid &id)
{
    const auto found = std::find_if(
        trips.begin(),
        trips.end(),
        [&id](const TravelTrip &trip) {
            return trip.id == id;
        }
    );

    return found == trips.end() ? nullptr : &*found;
}

const TravelTrip *findTrip(
    const QVector<TravelTrip> &trips,
    const QUuid &id)
{
    const auto found = std::find_if(
        trips.cbegin(),
        trips.cend(),
        [&id](const TravelTrip &trip) {
            return trip.id == id;
        }
    );

    return found == trips.cend() ? nullptr : &*found;
}

}

void TravelManager::addTrip(const TravelTrip &trip)
{
    m_trips.append(trip);
}

bool TravelManager::updateTrip(const TravelTrip &trip)
{
    auto *existing = findTrip(m_trips, trip.id);

    if (!existing) {
        return false;
    }

    const auto photos = existing->photos;
    const auto expenses = existing->expenses;
    const auto notes = existing->notes;

    *existing = trip;
    existing->photos = photos;
    existing->expenses = expenses;
    existing->notes = notes;
    return true;
}

bool TravelManager::removeTrip(const QUuid &id)
{
    const auto oldSize = m_trips.size();

    m_trips.erase(
        std::remove_if(
            m_trips.begin(),
            m_trips.end(),
            [&id](const TravelTrip &trip) {
                return trip.id == id;
            }
        ),
        m_trips.end()
    );

    return m_trips.size() != oldSize;
}

const QVector<TravelTrip> &
TravelManager::trips() const noexcept
{
    return m_trips;
}

const TravelTrip *
TravelManager::tripForId(const QUuid &id) const
{
    return findTrip(m_trips, id);
}

bool TravelManager::addPhoto(
    const QUuid &tripId,
    const TravelPhoto &photo)
{
    auto *trip = findTrip(m_trips, tripId);

    if (!trip) {
        return false;
    }

    trip->photos.append(photo);
    return true;
}

bool TravelManager::removePhoto(
    const QUuid &tripId,
    const QUuid &photoId)
{
    auto *trip = findTrip(m_trips, tripId);

    if (!trip) {
        return false;
    }

    const auto oldSize = trip->photos.size();

    trip->photos.erase(
        std::remove_if(
            trip->photos.begin(),
            trip->photos.end(),
            [&photoId](const TravelPhoto &photo) {
                return photo.id == photoId;
            }
        ),
        trip->photos.end()
    );

    return trip->photos.size() != oldSize;
}

bool TravelManager::updatePhoto(
    const QUuid &tripId,
    const TravelPhoto &photo)
{
    auto *trip = findTrip(m_trips, tripId);

    if (!trip) {
        return false;
    }

    for (auto &existing : trip->photos) {
        if (existing.id == photo.id) {
            existing = photo;
            return true;
        }
    }

    return false;
}

bool TravelManager::addExpense(
    const QUuid &tripId,
    const TravelExpense &expense)
{
    auto *trip = findTrip(m_trips, tripId);

    if (!trip) {
        return false;
    }

    trip->expenses.append(expense);
    return true;
}

bool TravelManager::updateExpense(
    const QUuid &tripId,
    const TravelExpense &expense)
{
    auto *trip = findTrip(m_trips, tripId);

    if (!trip) {
        return false;
    }

    for (auto &existing : trip->expenses) {
        if (existing.id == expense.id) {
            existing = expense;
            return true;
        }
    }

    return false;
}

bool TravelManager::removeExpense(
    const QUuid &tripId,
    const QUuid &expenseId)
{
    auto *trip = findTrip(m_trips, tripId);

    if (!trip) {
        return false;
    }

    const auto oldSize = trip->expenses.size();

    trip->expenses.erase(
        std::remove_if(
            trip->expenses.begin(),
            trip->expenses.end(),
            [&expenseId](const TravelExpense &expense) {
                return expense.id == expenseId;
            }
        ),
        trip->expenses.end()
    );

    return trip->expenses.size() != oldSize;
}

bool TravelManager::addNote(
    const QUuid &tripId,
    const TravelNote &note)
{
    auto *trip = findTrip(m_trips, tripId);

    if (!trip) {
        return false;
    }

    trip->notes.append(note);
    return true;
}

bool TravelManager::removeNote(
    const QUuid &tripId,
    const QUuid &noteId)
{
    auto *trip = findTrip(m_trips, tripId);

    if (!trip) {
        return false;
    }

    const auto oldSize = trip->notes.size();

    trip->notes.erase(
        std::remove_if(
            trip->notes.begin(),
            trip->notes.end(),
            [&noteId](const TravelNote &note) {
                return note.id == noteId;
            }
        ),
        trip->notes.end()
    );

    return trip->notes.size() != oldSize;
}

QMap<QString, double>
TravelManager::totalsForTrip(const QUuid &tripId) const
{
    QMap<QString, double> totals;
    const auto *trip = findTrip(m_trips, tripId);

    if (!trip) {
        return totals;
    }

    for (const auto &expense : trip->expenses) {
        totals[expense.currency] += expense.amount;
    }

    for (const auto &photo : trip->photos) {
        if (photo.costAmount > 0.0) {
            totals[photo.costCurrency] += photo.costAmount;
        }
    }

    return totals;
}

QMap<QString, double>
TravelManager::totalsForMonth(
    int year,
    int month) const
{
    QMap<QString, double> totals;

    for (const auto &trip : m_trips) {
        for (const auto &expense : trip.expenses) {
            if (expense.date.year() == year &&
                expense.date.month() == month) {
                totals[expense.currency] += expense.amount;
            }
        }

        for (const auto &photo : trip.photos) {
            if (photo.costAmount > 0.0 &&
                photo.costDate.year() == year &&
                photo.costDate.month() == month) {
                totals[photo.costCurrency] += photo.costAmount;
            }
        }
    }

    return totals;
}

QMap<QString, double>
TravelManager::totalsForYear(int year) const
{
    QMap<QString, double> totals;

    for (const auto &trip : m_trips) {
        for (const auto &expense : trip.expenses) {
            if (expense.date.year() == year) {
                totals[expense.currency] += expense.amount;
            }
        }

        for (const auto &photo : trip.photos) {
            if (photo.costAmount > 0.0 &&
                photo.costDate.year() == year) {
                totals[photo.costCurrency] += photo.costAmount;
            }
        }
    }

    return totals;
}
