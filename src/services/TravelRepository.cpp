#include "services/TravelRepository.hpp"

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

namespace {

QJsonObject photoToJson(const TravelPhoto &photo)
{
    QJsonObject object;
    object["id"] = photo.id.toString();
    object["filePath"] = photo.filePath;
    object["caption"] = photo.caption;
    object["capturedAt"] =
        photo.capturedAt.toString(Qt::ISODate);
    object["latitude"] = photo.latitude;
    object["longitude"] = photo.longitude;
    object["approximate"] = photo.approximate;
    object["note"] = photo.note;
    object["costCategory"] = photo.costCategory;
    object["costAmount"] = photo.costAmount;
    object["costCurrency"] = photo.costCurrency;
    object["costDate"] =
        photo.costDate.toString(Qt::ISODate);
    return object;
}

TravelPhoto photoFromJson(const QJsonObject &object)
{
    TravelPhoto photo;
    photo.id = QUuid(object.value("id").toString());
    photo.filePath = object.value("filePath").toString();
    photo.caption = object.value("caption").toString();
    photo.capturedAt = QDateTime::fromString(
        object.value("capturedAt").toString(),
        Qt::ISODate
    );
    photo.latitude = object.value("latitude").toDouble();
    photo.longitude = object.value("longitude").toDouble();
    photo.approximate =
        object.value("approximate").toBool(false);
    photo.note = object.value("note").toString();
    photo.costCategory =
        object.value("costCategory").toString("Inne");
    photo.costAmount =
        object.value("costAmount").toDouble();
    photo.costCurrency =
        object.value("costCurrency").toString("PLN");
    photo.costDate = QDate::fromString(
        object.value("costDate").toString(),
        Qt::ISODate
    );
    return photo;
}

QJsonObject expenseToJson(const TravelExpense &expense)
{
    QJsonObject object;
    object["id"] = expense.id.toString();
    object["category"] = expense.category;
    object["description"] = expense.description;
    object["amount"] = expense.amount;
    object["currency"] = expense.currency;
    object["date"] = expense.date.toString(Qt::ISODate);
    return object;
}

TravelExpense expenseFromJson(const QJsonObject &object)
{
    TravelExpense expense;
    expense.id = QUuid(object.value("id").toString());
    expense.category =
        object.value("category").toString("Inne");
    expense.description =
        object.value("description").toString();
    expense.amount = object.value("amount").toDouble();
    expense.currency =
        object.value("currency").toString("PLN");
    expense.date = QDate::fromString(
        object.value("date").toString(),
        Qt::ISODate
    );
    return expense;
}

QJsonObject noteToJson(const TravelNote &note)
{
    QJsonObject object;
    object["id"] = note.id.toString();
    object["text"] = note.text;
    object["dateTime"] =
        note.dateTime.toString(Qt::ISODate);
    return object;
}

TravelNote noteFromJson(const QJsonObject &object)
{
    TravelNote note;
    note.id = QUuid(object.value("id").toString());
    note.text = object.value("text").toString();
    note.dateTime = QDateTime::fromString(
        object.value("dateTime").toString(),
        Qt::ISODate
    );
    return note;
}

QJsonObject tripToJson(const TravelTrip &trip)
{
    QJsonObject object;
    object["id"] = trip.id.toString();
    object["name"] = trip.name;
    object["note"] = trip.note;
    object["startDate"] =
        trip.startDate.toString(Qt::ISODate);
    object["endDate"] =
        trip.endDate.toString(Qt::ISODate);

    QJsonArray photos;
    for (const auto &photo : trip.photos) {
        photos.append(photoToJson(photo));
    }
    object["photos"] = photos;

    QJsonArray expenses;
    for (const auto &expense : trip.expenses) {
        expenses.append(expenseToJson(expense));
    }
    object["expenses"] = expenses;

    QJsonArray notes;
    for (const auto &note : trip.notes) {
        notes.append(noteToJson(note));
    }
    object["notes"] = notes;

    return object;
}

TravelTrip tripFromJson(const QJsonObject &object)
{
    TravelTrip trip;
    trip.id = QUuid(object.value("id").toString());
    trip.name = object.value("name").toString();
    trip.note = object.value("note").toString();
    trip.startDate = QDate::fromString(
        object.value("startDate").toString(),
        Qt::ISODate
    );
    trip.endDate = QDate::fromString(
        object.value("endDate").toString(),
        Qt::ISODate
    );

    const QJsonArray photos =
        object.value("photos").toArray();

    for (const auto &value : photos) {
        if (value.isObject()) {
            trip.photos.append(
                photoFromJson(value.toObject())
            );
        }
    }

    const QJsonArray expenses =
        object.value("expenses").toArray();

    for (const auto &value : expenses) {
        if (value.isObject()) {
            trip.expenses.append(
                expenseFromJson(value.toObject())
            );
        }
    }

    const QJsonArray notes =
        object.value("notes").toArray();

    for (const auto &value : notes) {
        if (value.isObject()) {
            trip.notes.append(
                noteFromJson(value.toObject())
            );
        }
    }

    return trip;
}

}

TravelRepository::TravelRepository()
{
    const QString directory =
        QStandardPaths::writableLocation(
            QStandardPaths::AppLocalDataLocation
        );

    m_filePath = directory + "/travel.json";
}

QVector<TravelTrip> TravelRepository::load() const
{
    QVector<TravelTrip> trips;
    QFile file(m_filePath);

    if (!file.exists()) {
        return trips;
    }

    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Nie można otworzyć dziennika podróży:"
                   << m_filePath;
        return trips;
    }

    QJsonParseError parseError;
    const QJsonDocument document =
        QJsonDocument::fromJson(file.readAll(), &parseError);

    if (parseError.error != QJsonParseError::NoError ||
        !document.isArray()) {
        qWarning() << "Niepoprawny plik dziennika podróży:"
                   << parseError.errorString();
        return trips;
    }

    for (const auto &value : document.array()) {
        if (!value.isObject()) {
            continue;
        }

        TravelTrip trip =
            tripFromJson(value.toObject());

        if (trip.id.isNull() ||
            trip.name.trimmed().isEmpty()) {
            continue;
        }

        trips.append(trip);
    }

    return trips;
}

bool TravelRepository::save(
    const QVector<TravelTrip> &trips) const
{
    const QFileInfo info(m_filePath);
    QDir directory;

    if (!directory.mkpath(info.absolutePath())) {
        qWarning() << "Nie można utworzyć katalogu podróży.";
        return false;
    }

    QJsonArray array;

    for (const auto &trip : trips) {
        array.append(tripToJson(trip));
    }

    QSaveFile file(m_filePath);

    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "Nie można zapisać dziennika podróży:"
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
