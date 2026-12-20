#include "ui/TravelView.hpp"

#include "core/TravelManager.hpp"
#include "services/ExifGpsReader.hpp"
#include "ui/PhotoPopup.hpp"
#include "ui/TravelExpenseDialog.hpp"
#include "ui/TravelTripDialog.hpp"

#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QLabel>
#include <QMessageBox>
#include <QTableWidget>
#include <QStringList>

#include <algorithm>

void TravelView::refreshPhotos()
{
    m_photoTable->setRowCount(0);
    const auto *trip =
        m_manager.tripForId(m_selectedTripId);

    if (!trip) {
        return;
    }

    for (const auto &photo : trip->photos) {
        const int row = m_photoTable->rowCount();
        m_photoTable->insertRow(row);

        auto *name =
            new QTableWidgetItem(
                QFileInfo(photo.filePath).fileName()
            );
        name->setData(Qt::UserRole, photo.id.toString());

        m_photoTable->setItem(row, 0, name);
        m_photoTable->setItem(
            row,
            1,
            new QTableWidgetItem(
                photo.capturedAt.toString("dd.MM.yyyy HH:mm")
            )
        );
        m_photoTable->setItem(
            row,
            2,
            new QTableWidgetItem(
                QString("%1, %2")
                    .arg(photo.latitude, 0, 'f', 5)
                    .arg(photo.longitude, 0, 'f', 5)
            )
        );
        m_photoTable->setItem(
            row,
            3,
            new QTableWidgetItem(
                photo.approximate ? tr("Tak") : tr("Nie")
            )
        );
        m_photoTable->setItem(
            row,
            4,
            new QTableWidgetItem(photo.filePath)
        );
    }

    m_photoTable->resizeColumnsToContents();
}

void TravelView::refreshExpenses()
{
    m_expenseTable->setRowCount(0);
    const auto *trip =
        m_manager.tripForId(m_selectedTripId);

    if (!trip) {
        return;
    }

    for (const auto &expense : trip->expenses) {
        const int row = m_expenseTable->rowCount();
        m_expenseTable->insertRow(row);

        auto *category =
            new QTableWidgetItem(expense.category);
        category->setData(
            Qt::UserRole,
            expense.id.toString()
        );

        m_expenseTable->setItem(row, 0, category);
        m_expenseTable->setItem(
            row,
            1,
            new QTableWidgetItem(expense.description)
        );
        m_expenseTable->setItem(
            row,
            2,
            new QTableWidgetItem(
                QString::number(expense.amount, 'f', 2)
            )
        );
        m_expenseTable->setItem(
            row,
            3,
            new QTableWidgetItem(expense.currency)
        );
        m_expenseTable->setItem(
            row,
            4,
            new QTableWidgetItem(
                expense.date.toString("dd.MM.yyyy")
            )
        );
    }

    m_expenseTable->resizeColumnsToContents();
}

void TravelView::refreshNotes()
{
    m_noteTable->setRowCount(0);
    const auto *trip =
        m_manager.tripForId(m_selectedTripId);

    if (!trip) {
        return;
    }

    for (const auto &note : trip->notes) {
        const int row = m_noteTable->rowCount();
        m_noteTable->insertRow(row);

        auto *date =
            new QTableWidgetItem(
                note.dateTime.toString("dd.MM.yyyy HH:mm")
            );
        date->setData(Qt::UserRole, note.id.toString());

        m_noteTable->setItem(row, 0, date);
        m_noteTable->setItem(
            row,
            1,
            new QTableWidgetItem(note.text)
        );
    }

    m_noteTable->resizeColumnsToContents();
}

QString TravelView::formatTotals(
    const QMap<QString, double> &totals) const
{
    if (totals.isEmpty()) {
        return tr("0");
    }

    QStringList values;

    for (auto it = totals.cbegin();
         it != totals.cend();
         ++it) {
        values.append(
            QString("%1 %2")
                .arg(it.value(), 0, 'f', 2)
                .arg(it.key())
        );
    }

    return values.join(", ");
}

void TravelView::refreshSummaries()
{
    const QDate today = QDate::currentDate();

    m_tripSummaryLabel->setText(
        tr("Wyprawa: %1").arg(
            formatTotals(
                m_manager.totalsForTrip(m_selectedTripId)
            )
        )
    );

    m_monthSummaryLabel->setText(
        tr("Miesiąc: %1").arg(
            formatTotals(
                m_manager.totalsForMonth(
                    today.year(),
                    today.month()
                )
            )
        )
    );

    m_yearSummaryLabel->setText(
        tr("Rok: %1").arg(
            formatTotals(
                m_manager.totalsForYear(today.year())
            )
        )
    );
}

void TravelView::addTrip()
{
    TravelTripDialog dialog(this);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    m_manager.addTrip(dialog.trip());
    refreshTrips();
    emit travelChanged();
}

void TravelView::editSelectedTrip()
{
    const auto *trip =
        m_manager.tripForId(m_selectedTripId);

    if (!trip) {
        return;
    }

    TravelTripDialog dialog(this);
    dialog.setTrip(*trip);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    if (m_manager.updateTrip(dialog.trip())) {
        refreshTrips();
        emit travelChanged();
    }
}

void TravelView::removeSelectedTrip()
{
    if (m_selectedTripId.isNull()) {
        return;
    }

    const auto answer = QMessageBox::question(
        this,
        tr("Usuwanie wycieczki"),
        tr("Czy na pewno usunąć zaznaczoną wycieczkę?"),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );

    if (answer != QMessageBox::Yes) {
        return;
    }

    if (m_manager.removeTrip(m_selectedTripId)) {
        refreshTrips();
        emit travelChanged();
    }
}

void TravelView::addPhotos()
{
    if (m_selectedTripId.isNull()) {
        return;
    }

    const QStringList paths =
        QFileDialog::getOpenFileNames(
            this,
            tr("Dodaj zdjęcia"),
            {},
            tr("Zdjęcia (*.jpg *.jpeg *.png *.webp)")
        );

    for (const auto &path : paths) {
        TravelPhoto photo;
        photo.filePath = path;
        photo.caption =
            QFileInfo(path).completeBaseName();
        photo.capturedAt =
            QFileInfo(path).birthTime();

        const auto gps =
            ExifGpsReader::read(path);

        if (gps) {
            photo.latitude = gps->y();
            photo.longitude = gps->x();
            photo.approximate = false;
            m_manager.addPhoto(
                m_selectedTripId,
                photo
            );
            continue;
        }

        m_pendingPhotoPath = path;
        QMessageBox::information(
            this,
            tr("Brak lokalizacji GPS"),
            tr(
                "Zdjęcie nie ma danych GPS. "
                "Kliknij miejsce na mapie, aby "
                "ustawić przybliżoną lokalizację."
            )
        );
        break;
    }

    refreshSelectedTrip();
    emit travelChanged();
}

void TravelView::placePendingPhoto(
    const QPointF &location)
{
    if (m_pendingPhotoPath.isEmpty() ||
        m_selectedTripId.isNull()) {
        return;
    }

    TravelPhoto photo;
    photo.filePath = m_pendingPhotoPath;
    photo.caption =
        QFileInfo(m_pendingPhotoPath)
            .completeBaseName();
    photo.capturedAt =
        QFileInfo(m_pendingPhotoPath).birthTime();
    photo.latitude = location.y();
    photo.longitude = location.x();
    photo.approximate = true;

    m_manager.addPhoto(
        m_selectedTripId,
        photo
    );

    m_pendingPhotoPath.clear();
    refreshSelectedTrip();
    emit travelChanged();
}

void TravelView::showPhotoPopup(
    const QString &photoId)
{
    const auto *trip =
        m_manager.tripForId(m_selectedTripId);

    if (!trip) {
        return;
    }

    const QUuid id(photoId);

    const auto found =
        std::find_if(
            trip->photos.cbegin(),
            trip->photos.cend(),
            [&id](const TravelPhoto &photo) {
                return photo.id == id;
            }
        );

    if (found == trip->photos.cend()) {
        return;
    }

    PhotoPopup popup(this);
    popup.setPhoto(*found);

    if (popup.exec() != QDialog::Accepted) {
        return;
    }

    if (m_manager.updatePhoto(
            m_selectedTripId,
            popup.photo())) {
        refreshSelectedTrip();
        emit travelChanged();
    }
}

void TravelView::removeSelectedPhoto()
{
    const int row = m_photoTable->currentRow();

    if (row < 0) {
        return;
    }

    const QUuid photoId(
        m_photoTable->item(row, 0)
            ->data(Qt::UserRole)
            .toString()
    );

    if (m_manager.removePhoto(
            m_selectedTripId,
            photoId)) {
        refreshSelectedTrip();
        emit travelChanged();
    }
}

void TravelView::addExpense()
{
    if (m_selectedTripId.isNull()) {
        return;
    }

    TravelExpenseDialog dialog(this);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    m_manager.addExpense(
        m_selectedTripId,
        dialog.expense()
    );

    refreshSelectedTrip();
    emit travelChanged();
}

void TravelView::editSelectedExpense()
{
    const int row = m_expenseTable->currentRow();

    if (row < 0) {
        return;
    }

    const QUuid expenseId(
        m_expenseTable->item(row, 0)
            ->data(Qt::UserRole)
            .toString()
    );

    const auto *trip =
        m_manager.tripForId(m_selectedTripId);

    if (!trip) {
        return;
    }

    const auto found =
        std::find_if(
            trip->expenses.cbegin(),
            trip->expenses.cend(),
            [&expenseId](const TravelExpense &expense) {
                return expense.id == expenseId;
            }
        );

    if (found == trip->expenses.cend()) {
        return;
    }

    TravelExpenseDialog dialog(this);
    dialog.setExpense(*found);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    if (m_manager.updateExpense(
            m_selectedTripId,
            dialog.expense())) {
        refreshSelectedTrip();
        emit travelChanged();
    }
}

void TravelView::removeSelectedExpense()
{
    const int row = m_expenseTable->currentRow();

    if (row < 0) {
        return;
    }

    const QUuid expenseId(
        m_expenseTable->item(row, 0)
            ->data(Qt::UserRole)
            .toString()
    );

    if (m_manager.removeExpense(
            m_selectedTripId,
            expenseId)) {
        refreshSelectedTrip();
        emit travelChanged();
    }
}

void TravelView::addNote()
{
    if (m_selectedTripId.isNull()) {
        return;
    }

    bool ok = false;
    const QString text =
        QInputDialog::getMultiLineText(
            this,
            tr("Nowa notatka"),
            tr("Treść notatki:"),
            {},
            &ok
        ).trimmed();

    if (!ok || text.isEmpty()) {
        return;
    }

    TravelNote note;
    note.text = text;
    note.dateTime = QDateTime::currentDateTime();

    m_manager.addNote(
        m_selectedTripId,
        note
    );

    refreshSelectedTrip();
    emit travelChanged();
}

void TravelView::removeSelectedNote()
{
    const int row = m_noteTable->currentRow();

    if (row < 0) {
        return;
    }

    const QUuid noteId(
        m_noteTable->item(row, 0)
            ->data(Qt::UserRole)
            .toString()
    );

    if (m_manager.removeNote(
            m_selectedTripId,
            noteId)) {
        refreshSelectedTrip();
        emit travelChanged();
    }
}
