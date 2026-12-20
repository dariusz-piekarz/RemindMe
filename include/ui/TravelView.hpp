#pragma once

#include "models/TravelTrip.hpp"

#include <QMap>
#include <QPointF>
#include <QWidget>

class TravelManager;
class QGraphicsView;
class QLabel;
class QListWidget;
class QPushButton;
class QTableWidget;
class QTabWidget;

class TravelView final : public QWidget
{
    Q_OBJECT

public:
    explicit TravelView(
        TravelManager &manager,
        QWidget *parent = nullptr
    );

signals:
    void travelChanged();

private:
    void setupUi();
    void setupConnections();
    void refreshTrips();
    void refreshSelectedTrip();
    void refreshMap();
    void refreshPhotos();
    void refreshExpenses();
    void refreshNotes();
    void refreshSummaries();

    void addTrip();
    void editSelectedTrip();
    void removeSelectedTrip();
    void selectTrip(int row);

    void addPhotos();
    void removeSelectedPhoto();
    void placePendingPhoto(const QPointF &location);
    void showPhotoPopup(const QString &photoId);

    void addExpense();
    void editSelectedExpense();
    void removeSelectedExpense();

    void addNote();
    void removeSelectedNote();

    QString formatTotals(
        const QMap<QString, double> &totals
    ) const;

    TravelManager &m_manager;
    QUuid m_selectedTripId;
    QString m_pendingPhotoPath;

    QListWidget *m_tripList = nullptr;
    QPushButton *m_addTripButton = nullptr;
    QPushButton *m_editTripButton = nullptr;
    QPushButton *m_removeTripButton = nullptr;

    QTabWidget *m_tabs = nullptr;
    QGraphicsView *m_mapView = nullptr;
    QTableWidget *m_photoTable = nullptr;
    QPushButton *m_addPhotoButton = nullptr;
    QPushButton *m_removePhotoButton = nullptr;
    QPushButton *m_zoomInButton = nullptr;
    QPushButton *m_zoomOutButton = nullptr;

    QTableWidget *m_expenseTable = nullptr;
    QPushButton *m_addExpenseButton = nullptr;
    QPushButton *m_editExpenseButton = nullptr;
    QPushButton *m_removeExpenseButton = nullptr;
    QLabel *m_tripSummaryLabel = nullptr;
    QLabel *m_monthSummaryLabel = nullptr;
    QLabel *m_yearSummaryLabel = nullptr;

    QTableWidget *m_noteTable = nullptr;
    QPushButton *m_addNoteButton = nullptr;
    QPushButton *m_removeNoteButton = nullptr;
};
