#include "ui/TravelView.hpp"

#include "core/TravelManager.hpp"
#include "services/ExifGpsReader.hpp"
#include "ui/TravelTripDialog.hpp"
#include "ui/TravelExpenseDialog.hpp"
#include "ui/PhotoPopup.hpp"

#include <QGraphicsEllipseItem>
#include <QGraphicsItem>
#include <QGraphicsPixmapItem>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QFileInfo>
#include <QMouseEvent>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QPixmap>
#include <QResizeEvent>
#include <QStandardPaths>
#include <QStringList>
#include <QUrl>
#include <QWheelEvent>
#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <algorithm>
#include <cmath>

namespace {

constexpr int tileSize = 256;
constexpr int minZoom = 2;
constexpr int maxZoom = 10;
constexpr double pi = 3.14159265358979323846;

double worldSize(int zoom)
{
    return static_cast<double>(
        (1 << zoom) * tileSize
    );
}

QPointF locationToPoint(
    const QPointF &location,
    int zoom)
{
    const double size = worldSize(zoom);
    const double latitude =
        qBound(-85.05112878,
               location.y(),
               85.05112878);

    const double sinLatitude =
        std::sin(latitude * pi / 180.0);

    return {
        (location.x() + 180.0) / 360.0 * size,
        (0.5 -
         std::log(
             (1.0 + sinLatitude) /
             (1.0 - sinLatitude)
         ) /
         (4.0 * pi)) * size
    };
}

QPointF pointToLocation(
    const QPointF &point,
    int zoom)
{
    const double size = worldSize(zoom);
    const double longitude =
        point.x() / size * 360.0 - 180.0;
    const double n =
        pi - 2.0 * pi * point.y() / size;
    const double latitude =
        180.0 / pi *
        std::atan(std::sinh(n));

    return {longitude, latitude};
}

class OnlineMapWidget final : public QGraphicsView
{
    Q_OBJECT

public:
    explicit OnlineMapWidget(QWidget *parent = nullptr)
        : QGraphicsView(parent),
          m_scene(new QGraphicsScene(this)),
          m_network(new QNetworkAccessManager(this))
    {
        setScene(m_scene);
        setRenderHints(
            QPainter::Antialiasing |
            QPainter::SmoothPixmapTransform
        );
        setDragMode(QGraphicsView::ScrollHandDrag);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setZoom(minZoom);
        centerOn(worldSize(m_zoom) / 2.0,
                 worldSize(m_zoom) / 2.0);
    }

    void clearPins()
    {
        for (auto *item : m_pins) {
            m_scene->removeItem(item);
            delete item;
        }

        m_pins.clear();
    }

    void addPin(
        const QPointF &location,
        const QString &caption,
        bool approximate,
        const QString &photoId)
    {
        const QPointF point =
            locationToPoint(location, m_zoom);

        auto *pin = m_scene->addEllipse(
            -7,
            -7,
            14,
            14,
            QPen(QColor("#FFFFFF")),
            QBrush(
                approximate
                    ? QColor("#FFB347")
                    : QColor("#60CDFF")
            )
        );

        pin->setPos(point);
        pin->setZValue(10);
        pin->setToolTip(caption);
        pin->setData(Qt::UserRole, photoId);
        pin->setAcceptedMouseButtons(Qt::LeftButton);
        m_pins.append(pin);
    }

    void zoomIn()
    {
        setZoom(m_zoom + 1);
    }

    void zoomOut()
    {
        setZoom(m_zoom - 1);
    }

signals:
    void locationSelected(const QPointF &location);
    void photoSelected(const QString &photoId);

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() != Qt::LeftButton) {
            QGraphicsView::mousePressEvent(event);
            return;
        }

        m_pressPosition =
            event->position().toPoint();
        m_moved = false;

        QGraphicsView::mousePressEvent(event);
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (event->buttons() & Qt::LeftButton &&
            (event->position().toPoint() -
             m_pressPosition).manhattanLength() > 3) {
            m_moved = true;
        }

        QGraphicsView::mouseMoveEvent(event);
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (event->button() != Qt::LeftButton) {
            QGraphicsView::mouseReleaseEvent(event);
            return;
        }

        if (!m_moved) {
            auto *item =
                itemAt(event->position().toPoint());

            if (item &&
                item->data(Qt::UserRole).isValid()) {
                emit photoSelected(
                    item->data(Qt::UserRole).toString()
                );
            } else {
                const QPointF scenePosition =
                    mapToScene(
                        event->position().toPoint()
                    );

                const double size = worldSize(m_zoom);

                if (scenePosition.x() >= 0 &&
                    scenePosition.x() <= size &&
                    scenePosition.y() >= 0 &&
                    scenePosition.y() <= size) {
                    emit locationSelected(
                        pointToLocation(
                            scenePosition,
                            m_zoom
                        )
                    );
                }
            }
        }

        QGraphicsView::mouseReleaseEvent(event);
    }

    void resizeEvent(QResizeEvent *event) override
    {
        QGraphicsView::resizeEvent(event);
        loadVisibleTiles();
    }

    void scrollContentsBy(
        int dx,
        int dy) override
    {
        QGraphicsView::scrollContentsBy(dx, dy);
        loadVisibleTiles();
    }

    void wheelEvent(QWheelEvent *event) override
    {
        if (event->angleDelta().y() > 0) {
            zoomIn();
        } else if (event->angleDelta().y() < 0) {
            zoomOut();
        }

        event->accept();
    }

private:
    void setZoom(int zoom)
    {
        const QPointF oldLocation =
            pointToLocation(
                mapToScene(viewport()->rect().center()),
                m_zoom
            );

        m_zoom = qBound(minZoom, zoom, maxZoom);
        clearTiles();

        const double size = worldSize(m_zoom);
        m_scene->setSceneRect(0, 0, size, size);
        centerOn(locationToPoint(oldLocation, m_zoom));
        loadVisibleTiles();
    }

    void clearTiles()
    {
        for (auto *reply : m_pendingReplies) {
            reply->abort();
            reply->deleteLater();
        }

        m_pendingReplies.clear();

        for (auto *item : m_tileItems) {
            m_scene->removeItem(item);
            delete item;
        }

        m_tileItems.clear();
    }

    void loadVisibleTiles()
    {
        if (!m_scene) {
            return;
        }

        const QRectF visible =
            mapToScene(viewport()->rect())
                .boundingRect();

        const int tileCount = 1 << m_zoom;
        const int minX =
            qBound(
                0,
                static_cast<int>(
                    std::floor(visible.left() / tileSize)
                ),
                tileCount - 1
            );
        const int maxX =
            qBound(
                0,
                static_cast<int>(
                    std::floor(visible.right() / tileSize)
                ),
                tileCount - 1
            );
        const int minY =
            qBound(
                0,
                static_cast<int>(
                    std::floor(visible.top() / tileSize)
                ),
                tileCount - 1
            );
        const int maxY =
            qBound(
                0,
                static_cast<int>(
                    std::floor(visible.bottom() / tileSize)
                ),
                tileCount - 1
            );

        for (int y = minY; y <= maxY; ++y) {
            for (int x = minX; x <= maxX; ++x) {
                requestTile(x, y);
            }
        }

        pruneTiles(visible);
    }

    void requestTile(int x, int y)
    {
        const QString key =
            QString("%1/%2/%3")
                .arg(m_zoom)
                .arg(x)
                .arg(y);

        if (m_tileItems.contains(key) ||
            m_pendingReplies.contains(key)) {
            return;
        }

        const QString cachePath =
            QStandardPaths::writableLocation(
                QStandardPaths::AppLocalDataLocation
            ) +
            QString("/map_tiles/%1/%2/%3.png")
                .arg(m_zoom)
                .arg(x)
                .arg(y);

        QFileInfo cacheInfo(cachePath);

        if (cacheInfo.exists()) {
            QPixmap pixmap(cachePath);

            if (!pixmap.isNull()) {
                addTile(key, x, y, pixmap);
                return;
            }
        }

        QNetworkRequest request(
            QUrl(
                QString(
                    "https://tile.openstreetmap.org/"
                    "%1/%2/%3.png"
                )
                    .arg(m_zoom)
                    .arg(x)
                    .arg(y)
            )
        );
        request.setRawHeader(
            "User-Agent",
            "RemindMe/1.0"
        );

        auto *reply = m_network->get(request);
        reply->setProperty("tileKey", key);
        reply->setProperty("zoom", m_zoom);
        reply->setProperty("x", x);
        reply->setProperty("y", y);
        reply->setProperty("cachePath", cachePath);

        m_pendingReplies.insert(key, reply);

        connect(
            reply,
            &QNetworkReply::finished,
            this,
            [this, reply]() {
                const QString key =
                    reply->property("tileKey").toString();
                const int zoom =
                    reply->property("zoom").toInt();
                const int x =
                    reply->property("x").toInt();
                const int y =
                    reply->property("y").toInt();
                const QString cachePath =
                    reply->property("cachePath").toString();

                m_pendingReplies.remove(key);

                if (reply->error() ==
                        QNetworkReply::NoError &&
                    zoom == m_zoom) {
                    const QByteArray data =
                        reply->readAll();
                    QPixmap pixmap;

                    if (pixmap.loadFromData(data)) {
                        QDir().mkpath(
                            QFileInfo(cachePath)
                                .absolutePath()
                        );

                        QFile file(cachePath);

                        if (file.open(QIODevice::WriteOnly)) {
                            file.write(data);
                        }

                        addTile(key, x, y, pixmap);
                    }
                }

                reply->deleteLater();
            }
        );
    }

    void addTile(
        const QString &key,
        int x,
        int y,
        const QPixmap &pixmap)
    {
        if (m_tileItems.contains(key)) {
            return;
        }

        auto *item =
            m_scene->addPixmap(pixmap);
        item->setPos(
            x * tileSize,
            y * tileSize
        );
        item->setZValue(-1);
        m_tileItems.insert(key, item);
    }

    void pruneTiles(const QRectF &visible)
    {
        for (auto it = m_tileItems.begin();
             it != m_tileItems.end();) {
            if (!it.value()->sceneBoundingRect()
                     .intersects(visible)) {
                m_scene->removeItem(it.value());
                delete it.value();
                it = m_tileItems.erase(it);
            } else {
                ++it;
            }
        }
    }

    QGraphicsScene *m_scene = nullptr;
    QNetworkAccessManager *m_network = nullptr;
    QHash<QString, QGraphicsPixmapItem *> m_tileItems;
    QHash<QString, QNetworkReply *> m_pendingReplies;
    QVector<QGraphicsEllipseItem *> m_pins;
    QPoint m_pressPosition;
    bool m_moved = false;
    int m_zoom = minZoom;
};

}

TravelView::TravelView(
    TravelManager &manager,
    QWidget *parent)
    : QWidget(parent),
      m_manager(manager)
{
    setupUi();
    setupConnections();
    refreshTrips();
}

void TravelView::setupUi()
{
    auto *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(32, 32, 32, 32);
    mainLayout->setSpacing(24);

    auto *leftPanel = new QWidget(this);
    auto *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);

    auto *title = new QLabel(tr("Podróże"), leftPanel);
    title->setObjectName("pageTitle");
    leftLayout->addWidget(title);

    m_tripList = new QListWidget(leftPanel);
    leftLayout->addWidget(m_tripList);

    auto *tripButtons = new QHBoxLayout();
    m_addTripButton = 
        new QPushButton(tr("Dodaj"), leftPanel);
    m_addTripButton->setObjectName("primaryButton");
    m_editTripButton =
        new QPushButton(tr("Edytuj"), leftPanel);
    m_removeTripButton =
        new QPushButton(tr("Usuń"), leftPanel);

    tripButtons->addWidget(m_addTripButton);
    tripButtons->addWidget(m_editTripButton);
    tripButtons->addWidget(m_removeTripButton);
    leftLayout->addLayout(tripButtons);

    mainLayout->addWidget(leftPanel, 1);

    m_tabs = new QTabWidget(this);

    auto *mapPage = new QWidget(m_tabs);
    auto *mapLayout = new QVBoxLayout(mapPage);
    mapLayout->setContentsMargins(0, 0, 0, 0);

    m_mapView = new OnlineMapWidget(mapPage);
    m_mapView->setMinimumHeight(360);
    mapLayout->addWidget(m_mapView);

    auto *mapControls = new QHBoxLayout();
    m_zoomOutButton =
        new QPushButton(tr("−"), mapPage);
    m_zoomInButton =
        new QPushButton(tr("+"), mapPage);

    mapControls->addWidget(m_zoomOutButton);
    mapControls->addWidget(m_zoomInButton);
    mapControls->addStretch();
    mapLayout->addLayout(mapControls);

    auto *attribution = new QLabel(
        tr("© OpenStreetMap contributors"),
        mapPage
    );
    attribution->setObjectName("mapAttribution");
    mapLayout->addWidget(attribution);

    m_tabs->addTab(mapPage, tr("Mapa"));

    auto *photosPage = new QWidget(m_tabs);
    auto *photosLayout = new QVBoxLayout(photosPage);
    photosLayout->setContentsMargins(0, 0, 0, 0);

    m_photoTable = new QTableWidget(photosPage);
    m_photoTable->setColumnCount(5);
    m_photoTable->setHorizontalHeaderLabels({
        tr("Zdjęcie"),
        tr("Data"),
        tr("Lokalizacja"),
        tr("Przybliżona"),
        tr("Ścieżka")
    });
    m_photoTable->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );
    m_photoTable->setSelectionMode(
        QAbstractItemView::SingleSelection
    );
    m_photoTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );
    m_photoTable->verticalHeader()->setVisible(false);
    m_photoTable->horizontalHeader()
        ->setStretchLastSection(true);
    photosLayout->addWidget(m_photoTable);

    auto *photoButtons = new QHBoxLayout();
    m_addPhotoButton =
        new QPushButton(tr("Dodaj zdjęcia"), photosPage);
    m_addPhotoButton->setObjectName("primaryButton");
    m_removePhotoButton =
        new QPushButton(tr("Usuń"), photosPage);
    photoButtons->addWidget(m_addPhotoButton);
    photoButtons->addWidget(m_removePhotoButton);
    photoButtons->addStretch();
    photosLayout->addLayout(photoButtons);
    m_tabs->addTab(photosPage, tr("Zdjęcia"));

    auto *expensesPage = new QWidget(m_tabs);
    auto *expensesLayout = new QVBoxLayout(expensesPage);
    expensesLayout->setContentsMargins(0, 0, 0, 0);

    m_tripSummaryLabel = new QLabel(expensesPage);
    m_monthSummaryLabel = new QLabel(expensesPage);
    m_yearSummaryLabel = new QLabel(expensesPage);

    expensesLayout->addWidget(m_tripSummaryLabel);
    expensesLayout->addWidget(m_monthSummaryLabel);
    expensesLayout->addWidget(m_yearSummaryLabel);

    m_expenseTable = new QTableWidget(expensesPage);
    m_expenseTable->setColumnCount(5);
    m_expenseTable->setHorizontalHeaderLabels({
        tr("Kategoria"),
        tr("Opis"),
        tr("Kwota"),
        tr("Waluta"),
        tr("Data")
    });
    m_expenseTable->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );
    m_expenseTable->setSelectionMode(
        QAbstractItemView::SingleSelection
    );
    m_expenseTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );
    m_expenseTable->verticalHeader()->setVisible(false);
    m_expenseTable->horizontalHeader()
        ->setStretchLastSection(true);
    expensesLayout->addWidget(m_expenseTable);

    auto *expenseButtons = new QHBoxLayout();
    m_addExpenseButton =
        new QPushButton(tr("Dodaj koszt"), expensesPage);
    m_addExpenseButton->setObjectName("primaryButton");
    m_editExpenseButton =
        new QPushButton(tr("Edytuj"), expensesPage);
    m_removeExpenseButton =
        new QPushButton(tr("Usuń"), expensesPage);

    expenseButtons->addWidget(m_addExpenseButton);
    expenseButtons->addWidget(m_editExpenseButton);
    expenseButtons->addWidget(m_removeExpenseButton);
    expenseButtons->addStretch();
    expensesLayout->addLayout(expenseButtons);
    m_tabs->addTab(expensesPage, tr("Koszty"));

    auto *notesPage = new QWidget(m_tabs);
    auto *notesLayout = new QVBoxLayout(notesPage);
    notesLayout->setContentsMargins(0, 0, 0, 0);

    m_noteTable = new QTableWidget(notesPage);
    m_noteTable->setColumnCount(2);
    m_noteTable->setHorizontalHeaderLabels({
        tr("Data"),
        tr("Notatka")
    });
    m_noteTable->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );
    m_noteTable->setSelectionMode(
        QAbstractItemView::SingleSelection
    );
    m_noteTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );
    m_noteTable->verticalHeader()->setVisible(false);
    m_noteTable->horizontalHeader()
        ->setStretchLastSection(true);
    notesLayout->addWidget(m_noteTable);

    auto *noteButtons = new QHBoxLayout();
    m_addNoteButton =
        new QPushButton(tr("Dodaj notatkę"), notesPage);
    m_addNoteButton->setObjectName("primaryButton");
    m_removeNoteButton =
        new QPushButton(tr("Usuń"), notesPage);
    noteButtons->addWidget(m_addNoteButton);
    noteButtons->addWidget(m_removeNoteButton);
    noteButtons->addStretch();
    notesLayout->addLayout(noteButtons);
    m_tabs->addTab(notesPage, tr("Notatki"));

    mainLayout->addWidget(m_tabs, 4);
}

void TravelView::setupConnections()
{
    connect(
        m_addTripButton,
        &QPushButton::clicked,
        this,
        &TravelView::addTrip
    );

    connect(
        m_editTripButton,
        &QPushButton::clicked,
        this,
        &TravelView::editSelectedTrip
    );

    connect(
        m_removeTripButton,
        &QPushButton::clicked,
        this,
        &TravelView::removeSelectedTrip
    );

    connect(
        m_tripList,
        &QListWidget::currentRowChanged,
        this,
        &TravelView::selectTrip
    );

    connect(
        m_addPhotoButton,
        &QPushButton::clicked,
        this,
        &TravelView::addPhotos
    );

    connect(
        m_removePhotoButton,
        &QPushButton::clicked,
        this,
        &TravelView::removeSelectedPhoto
    );

    connect(
        m_addExpenseButton,
        &QPushButton::clicked,
        this,
        &TravelView::addExpense
    );

    connect(
        m_editExpenseButton,
        &QPushButton::clicked,
        this,
        &TravelView::editSelectedExpense
    );

    connect(
        m_removeExpenseButton,
        &QPushButton::clicked,
        this,
        &TravelView::removeSelectedExpense
    );

    connect(
        m_addNoteButton,
        &QPushButton::clicked,
        this,
        &TravelView::addNote
    );

    connect(
        m_removeNoteButton,
        &QPushButton::clicked,
        this,
        &TravelView::removeSelectedNote
    );

    auto *mapWidget =
        qobject_cast<OnlineMapWidget *>(m_mapView);

    connect(
        mapWidget,
        &OnlineMapWidget::locationSelected,
        this,
        &TravelView::placePendingPhoto
    );

    connect(
        mapWidget,
        &OnlineMapWidget::photoSelected,
        this,
        &TravelView::showPhotoPopup
    );

    connect(
        m_zoomInButton,
        &QPushButton::clicked,
        this,
        [this]() {
            if (auto *map =
                    qobject_cast<OnlineMapWidget *>(
                        m_mapView)) {
                map->zoomIn();
            }
        }
    );

    connect(
        m_zoomOutButton,
        &QPushButton::clicked,
        this,
        [this]() {
            if (auto *map =
                    qobject_cast<OnlineMapWidget *>(
                        m_mapView)) {
                map->zoomOut();
            }
        }
    );
}

void TravelView::refreshTrips()
{
    m_tripList->clear();

    for (const auto &trip : m_manager.trips()) {
        const QString dates =
            trip.startDate.toString("dd.MM.yyyy") +
            " - " +
            trip.endDate.toString("dd.MM.yyyy");

        auto *item = new QListWidgetItem(
            trip.name + "\n" + dates,
            m_tripList
        );
        item->setData(Qt::UserRole, trip.id.toString());
    }

    if (m_tripList->count() > 0) {
        m_tripList->setCurrentRow(0);
    } else {
        m_selectedTripId = {};
        refreshSelectedTrip();
    }
}

void TravelView::selectTrip(int row)
{
    if (row < 0) {
        m_selectedTripId = {};
        refreshSelectedTrip();
        return;
    }

    m_selectedTripId =
        QUuid(m_tripList->item(row)
                  ->data(Qt::UserRole)
                  .toString());

    refreshSelectedTrip();
}

void TravelView::refreshSelectedTrip()
{
    refreshMap();
    refreshPhotos();
    refreshExpenses();
    refreshNotes();
    refreshSummaries();
}

void TravelView::refreshMap()
{
    auto *map =
        qobject_cast<OnlineMapWidget *>(m_mapView);

    if (!map) {
        return;
    }

    map->clearPins();

    const auto *trip =
        m_manager.tripForId(m_selectedTripId);

    if (!trip) {
        return;
    }

    for (const auto &photo : trip->photos) {
        map->addPin(
            {photo.longitude, photo.latitude},
            photo.caption,
            photo.approximate,
            photo.id.toString()
        );
    }
}
#if 0
        const QPointF scenePosition =
            mapToScene(event->position().toPoint());

        const double size = worldSize(m_zoom);

        if (scenePosition.x() < 0 ||
            scenePosition.x() > size ||
            scenePosition.y() < 0 ||
            scenePosition.y() > size) {
            return;
        }

        emit locationSelected(
            pointToLocation(scenePosition, m_zoom)
        );
    }

    void resizeEvent(QResizeEvent *event) override
    {
        QGraphicsView::resizeEvent(event);
        loadVisibleTiles();
    }

    void scrollContentsBy(
        int dx,
        int dy) override
    {
        QGraphicsView::scrollContentsBy(dx, dy);
        loadVisibleTiles();
    }

    void wheelEvent(QWheelEvent *event) override
    {
        if (event->angleDelta().y() > 0) {
            zoomIn();
        } else if (event->angleDelta().y() < 0) {
            zoomOut();
        }

        event->accept();
    }

private:
    void setZoom(int zoom)
    {
        const QPointF oldLocation =
            pointToLocation(
                mapToScene(viewport()->rect().center()),
                m_zoom
            );

        m_zoom = qBound(minZoom, zoom, maxZoom);
        clearTiles();

        const double size = worldSize(m_zoom);
        m_scene->setSceneRect(0, 0, size, size);
        centerOn(locationToPoint(oldLocation, m_zoom));
        loadVisibleTiles();
    }

    void clearTiles()
    {
        for (auto *reply : m_pendingReplies) {
            reply->abort();
            reply->deleteLater();
        }

        m_pendingReplies.clear();

        for (auto *item : m_tileItems) {
            m_scene->removeItem(item);
            delete item;
        }

        m_tileItems.clear();
    }

    void loadVisibleTiles()
    {
        if (!m_scene) {
            return;
        }

        const QRectF visible =
            mapToScene(viewport()->rect())
                .boundingRect();

        const int tileCount = 1 << m_zoom;
        const int minX =
            qBound(
                0,
                static_cast<int>(
                    std::floor(visible.left() / tileSize)
                ),
                tileCount - 1
            );
        const int maxX =
            qBound(
                0,
                static_cast<int>(
                    std::floor(visible.right() / tileSize)
                ),
                tileCount - 1
            );
        const int minY =
            qBound(
                0,
                static_cast<int>(
                    std::floor(visible.top() / tileSize)
                ),
                tileCount - 1
            );
        const int maxY =
            qBound(
                0,
                static_cast<int>(
                    std::floor(visible.bottom() / tileSize)
                ),
                tileCount - 1
            );

        for (int y = minY; y <= maxY; ++y) {
            for (int x = minX; x <= maxX; ++x) {
                requestTile(x, y);
            }
        }

        pruneTiles(visible);
    }

    void requestTile(int x, int y)
    {
        const QString key =
            QString("%1/%2/%3")
                .arg(m_zoom)
                .arg(x)
                .arg(y);

        if (m_tileItems.contains(key) ||
            m_pendingReplies.contains(key)) {
            return;
        }

        const QString cachePath =
            QStandardPaths::writableLocation(
                QStandardPaths::AppLocalDataLocation
            ) +
            QString("/map_tiles/%1/%2/%3.png")
                .arg(m_zoom)
                .arg(x)
                .arg(y);

        QFileInfo cacheInfo(cachePath);

        if (cacheInfo.exists()) {
            QPixmap pixmap(cachePath);

            if (!pixmap.isNull()) {
                addTile(key, x, y, pixmap);
                return;
            }
        }

        QNetworkRequest request(
            QUrl(
                QString(
                    "https://tile.openstreetmap.org/"
                    "%1/%2/%3.png"
                )
                    .arg(m_zoom)
                    .arg(x)
                    .arg(y)
            )
        );
        request.setRawHeader(
            "User-Agent",
            "RemindMe/1.0"
        );

        auto *reply = m_network->get(request);
        reply->setProperty("tileKey", key);
        reply->setProperty("zoom", m_zoom);
        reply->setProperty("x", x);
        reply->setProperty("y", y);
        reply->setProperty("cachePath", cachePath);

        m_pendingReplies.insert(key, reply);

        connect(
            reply,
            &QNetworkReply::finished,
            this,
            [this, reply]() {
                const QString key =
                    reply->property("tileKey").toString();
                const int zoom =
                    reply->property("zoom").toInt();
                const int x =
                    reply->property("x").toInt();
                const int y =
                    reply->property("y").toInt();
                const QString cachePath =
                    reply->property("cachePath").toString();

                m_pendingReplies.remove(key);

                if (reply->error() ==
                        QNetworkReply::NoError &&
                    zoom == m_zoom) {
                    const QByteArray data =
                        reply->readAll();
                    QPixmap pixmap;

                    if (pixmap.loadFromData(data)) {
                        QDir().mkpath(
                            QFileInfo(cachePath)
                                .absolutePath()
                        );

                        QFile file(cachePath);

                        if (file.open(QIODevice::WriteOnly)) {
                            file.write(data);
                        }

                        addTile(key, x, y, pixmap);
                    }
                }

                reply->deleteLater();
            }
        );
    }

    void addTile(
        const QString &key,
        int x,
        int y,
        const QPixmap &pixmap)
    {
        if (m_tileItems.contains(key)) {
            return;
        }

        auto *item =
            m_scene->addPixmap(pixmap);
        item->setPos(
            x * tileSize,
            y * tileSize
        );
        item->setZValue(-1);
        m_tileItems.insert(key, item);
    }

    void pruneTiles(const QRectF &visible)
    {
        for (auto it = m_tileItems.begin();
             it != m_tileItems.end();) {
            if (!it.value()->sceneBoundingRect()
                     .intersects(visible)) {
                m_scene->removeItem(it.value());
                delete it.value();
                it = m_tileItems.erase(it);
            } else {
                ++it;
            }
        }
    }

    QGraphicsScene *m_scene = nullptr;
    QNetworkAccessManager *m_network = nullptr;
    QHash<QString, QGraphicsPixmapItem *> m_tileItems;
    QHash<QString, QNetworkReply *> m_pendingReplies;
    QVector<QGraphicsEllipseItem *> m_pins;
    int m_zoom = minZoom;
};

}

TravelView::TravelView(
    TravelManager &manager,
    QWidget *parent)
    : QWidget(parent),
      m_manager(manager)
{
    setupUi();
    setupConnections();
    refreshTrips();
}

void TravelView::setupUi()
{
    auto *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(32, 32, 32, 32);
    mainLayout->setSpacing(24);

    auto *leftPanel = new QWidget(this);
    auto *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);

    auto *title = new QLabel(tr("Podróże"), leftPanel);
    title->setObjectName("pageTitle");
    leftLayout->addWidget(title);

    m_tripList = new QListWidget(leftPanel);
    leftLayout->addWidget(m_tripList);

    auto *tripButtons = new QHBoxLayout();
    m_addTripButton =
        new QPushButton(tr("Dodaj"), leftPanel);
    m_addTripButton->setObjectName("primaryButton");
    m_editTripButton =
        new QPushButton(tr("Edytuj"), leftPanel);
    m_removeTripButton =
        new QPushButton(tr("Usuń"), leftPanel);

    tripButtons->addWidget(m_addTripButton);
    tripButtons->addWidget(m_editTripButton);
    tripButtons->addWidget(m_removeTripButton);
    leftLayout->addLayout(tripButtons);

    mainLayout->addWidget(leftPanel, 1);

    m_tabs = new QTabWidget(this);

    auto *mapPage = new QWidget(m_tabs);
    auto *mapLayout = new QVBoxLayout(mapPage);
    mapLayout->setContentsMargins(0, 0, 0, 0);

    m_mapView = new OnlineMapWidget(mapPage);
    m_mapView->setMinimumHeight(360);
    mapLayout->addWidget(m_mapView);

    auto *mapControls = new QHBoxLayout();
    m_zoomOutButton =
        new QPushButton(tr("−"), mapPage);
    m_zoomInButton =
        new QPushButton(tr("+"), mapPage);

    mapControls->addWidget(m_zoomOutButton);
    mapControls->addWidget(m_zoomInButton);
    mapControls->addStretch();
    mapLayout->addLayout(mapControls);

    auto *attribution = new QLabel(
        tr("© OpenStreetMap contributors"),
        mapPage
    );
    attribution->setObjectName("mapAttribution");
    mapLayout->addWidget(attribution);
    m_tabs->addTab(mapPage, tr("Mapa"));

    auto *photosPage = new QWidget(m_tabs);
    auto *photosLayout = new QVBoxLayout(photosPage);
    photosLayout->setContentsMargins(0, 0, 0, 0);

    m_photoTable = new QTableWidget(photosPage);
    m_photoTable->setColumnCount(5);
    m_photoTable->setHorizontalHeaderLabels({
        tr("Zdjęcie"),
        tr("Data"),
        tr("Lokalizacja"),
        tr("Przybliżona"),
        tr("Ścieżka")
    });
    m_photoTable->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );
    m_photoTable->setSelectionMode(
        QAbstractItemView::SingleSelection
    );
    m_photoTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );
    m_photoTable->verticalHeader()->setVisible(false);
    m_photoTable->horizontalHeader()
        ->setStretchLastSection(true);
    photosLayout->addWidget(m_photoTable);

    auto *photoButtons = new QHBoxLayout();
    m_addPhotoButton =
        new QPushButton(tr("Dodaj zdjęcia"), photosPage);
    m_addPhotoButton->setObjectName("primaryButton");
    m_removePhotoButton =
        new QPushButton(tr("Usuń"), photosPage);
    photoButtons->addWidget(m_addPhotoButton);
    photoButtons->addWidget(m_removePhotoButton);
    photoButtons->addStretch();
    photosLayout->addLayout(photoButtons);
    m_tabs->addTab(photosPage, tr("Zdjęcia"));

    auto *expensesPage = new QWidget(m_tabs);
    auto *expensesLayout = new QVBoxLayout(expensesPage);
    expensesLayout->setContentsMargins(0, 0, 0, 0);

    m_tripSummaryLabel = new QLabel(expensesPage);
    m_monthSummaryLabel = new QLabel(expensesPage);
    m_yearSummaryLabel = new QLabel(expensesPage);

    expensesLayout->addWidget(m_tripSummaryLabel);
    expensesLayout->addWidget(m_monthSummaryLabel);
    expensesLayout->addWidget(m_yearSummaryLabel);

    m_expenseTable = new QTableWidget(expensesPage);
    m_expenseTable->setColumnCount(5);
    m_expenseTable->setHorizontalHeaderLabels({
        tr("Kategoria"),
        tr("Opis"),
        tr("Kwota"),
        tr("Waluta"),
        tr("Data")
    });
    m_expenseTable->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );
    m_expenseTable->setSelectionMode(
        QAbstractItemView::SingleSelection
    );
    m_expenseTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );
    m_expenseTable->verticalHeader()->setVisible(false);
    m_expenseTable->horizontalHeader()
        ->setStretchLastSection(true);
    expensesLayout->addWidget(m_expenseTable);

    auto *expenseButtons = new QHBoxLayout();
    m_addExpenseButton =
        new QPushButton(tr("Dodaj koszt"), expensesPage);
    m_addExpenseButton->setObjectName("primaryButton");
    m_editExpenseButton =
        new QPushButton(tr("Edytuj"), expensesPage);
    m_removeExpenseButton =
        new QPushButton(tr("Usuń"), expensesPage);

    expenseButtons->addWidget(m_addExpenseButton);
    expenseButtons->addWidget(m_editExpenseButton);
    expenseButtons->addWidget(m_removeExpenseButton);
    expenseButtons->addStretch();
    expensesLayout->addLayout(expenseButtons);
    m_tabs->addTab(expensesPage, tr("Koszty"));

    auto *notesPage = new QWidget(m_tabs);
    auto *notesLayout = new QVBoxLayout(notesPage);
    notesLayout->setContentsMargins(0, 0, 0, 0);

    m_noteTable = new QTableWidget(notesPage);
    m_noteTable->setColumnCount(2);
    m_noteTable->setHorizontalHeaderLabels({
        tr("Data"),
        tr("Notatka")
    });
    m_noteTable->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );
    m_noteTable->setSelectionMode(
        QAbstractItemView::SingleSelection
    );
    m_noteTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );
    m_noteTable->verticalHeader()->setVisible(false);
    m_noteTable->horizontalHeader()
        ->setStretchLastSection(true);
    notesLayout->addWidget(m_noteTable);

    auto *noteButtons = new QHBoxLayout();
    m_addNoteButton =
        new QPushButton(tr("Dodaj notatkę"), notesPage);
    m_addNoteButton->setObjectName("primaryButton");
    m_removeNoteButton =
        new QPushButton(tr("Usuń"), notesPage);
    noteButtons->addWidget(m_addNoteButton);
    noteButtons->addWidget(m_removeNoteButton);
    noteButtons->addStretch();
    notesLayout->addLayout(noteButtons);
    m_tabs->addTab(notesPage, tr("Notatki"));

    mainLayout->addWidget(m_tabs, 4);
}

void TravelView::setupConnections()
{
    connect(
        m_addTripButton,
        &QPushButton::clicked,
        this,
        &TravelView::addTrip
    );

    connect(
        m_editTripButton,
        &QPushButton::clicked,
        this,
        &TravelView::editSelectedTrip
    );

    connect(
        m_removeTripButton,
        &QPushButton::clicked,
        this,
        &TravelView::removeSelectedTrip
    );

    connect(
        m_tripList,
        &QListWidget::currentRowChanged,
        this,
        &TravelView::selectTrip
    );

    connect(
        m_addPhotoButton,
        &QPushButton::clicked,
        this,
        &TravelView::addPhotos
    );

    connect(
        m_removePhotoButton,
        &QPushButton::clicked,
        this,
        &TravelView::removeSelectedPhoto
    );

    connect(
        m_addExpenseButton,
        &QPushButton::clicked,
        this,
        &TravelView::addExpense
    );

    connect(
        m_editExpenseButton,
        &QPushButton::clicked,
        this,
        &TravelView::editSelectedExpense
    );

    connect(
        m_removeExpenseButton,
        &QPushButton::clicked,
        this,
        &TravelView::removeSelectedExpense
    );

    connect(
        m_addNoteButton,
        &QPushButton::clicked,
        this,
        &TravelView::addNote
    );

    connect(
        m_removeNoteButton,
        &QPushButton::clicked,
        this,
        &TravelView::removeSelectedNote
    );

    auto *mapWidget =
        qobject_cast<OnlineMapWidget *>(m_mapView);

    connect(
        mapWidget,
        &OnlineMapWidget::locationSelected,
        this,
        &TravelView::placePendingPhoto
    );

    connect(
        m_zoomInButton,
        &QPushButton::clicked,
        this,
        [this]() {
            if (auto *map =
                    qobject_cast<OnlineMapWidget *>(
                        m_mapView)) {
                map->zoomIn();
            }
        }
    );

    connect(
        m_zoomOutButton,
        &QPushButton::clicked,
        this,
        [this]() {
            if (auto *map =
                    qobject_cast<OnlineMapWidget *>(
                        m_mapView)) {
                map->zoomOut();
            }
        }
    );
}

void TravelView::refreshTrips()
{
    m_tripList->clear();

    for (const auto &trip : m_manager.trips()) {
        const QString dates =
            trip.startDate.toString("dd.MM.yyyy") +
            " - " +
            trip.endDate.toString("dd.MM.yyyy");

        auto *item = new QListWidgetItem(
            trip.name + "\n" + dates,
            m_tripList
        );
        item->setData(Qt::UserRole, trip.id.toString());
    }

    if (m_tripList->count() > 0) {
        m_tripList->setCurrentRow(0);
    } else {
        m_selectedTripId = {};
        refreshSelectedTrip();
    }
}

void TravelView::selectTrip(int row)
{
    if (row < 0) {
        m_selectedTripId = {};
        refreshSelectedTrip();
        return;
    }

    m_selectedTripId =
        QUuid(m_tripList->item(row)
                  ->data(Qt::UserRole)
                  .toString());

    refreshSelectedTrip();
}

void TravelView::refreshSelectedTrip()
{
    refreshMap();
    refreshPhotos();
    refreshExpenses();
    refreshNotes();
    refreshSummaries();
}

void TravelView::refreshMap()
{
    auto *map =
        qobject_cast<OnlineMapWidget *>(m_mapView);

    if (!map) {
        return;
    }

    map->clearPins();

    const auto *trip =
        m_manager.tripForId(m_selectedTripId);

    if (!trip) {
        return;
    }

    for (const auto &photo : trip->photos) {
        map->addPin(
            {photo.longitude, photo.latitude},
            photo.caption,
            photo.approximate
        );
    }
}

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

        auto *nameItem =
            new QTableWidgetItem(
                QFileInfo(photo.filePath).fileName()
            );
        nameItem->setData(Qt::UserRole, photo.id.toString());

        m_photoTable->setItem(row, 0, nameItem);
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

        auto *categoryItem =
            new QTableWidgetItem(expense.category);
        categoryItem->setData(
            Qt::UserRole,
            expense.id.toString()
        );

        m_expenseTable->setItem(row, 0, categoryItem);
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

        auto *dateItem =
            new QTableWidgetItem(
                note.dateTime.toString("dd.MM.yyyy HH:mm")
            );
        dateItem->setData(Qt::UserRole, note.id.toString());

        m_noteTable->setItem(row, 0, dateItem);
        m_noteTable->setItem(
            row,
            1,
            new QTableWidgetItem(note.text)
        );
    }

    m_noteTable->resizeColumnsToContents();
}

void TravelView::refreshSummaries()
{
    const QDate today = QDate::currentDate();

    m_tripSummaryLabel->setText(
        tr("Wyprawa: %1")
            .arg(formatTotals(
                m_manager.totalsForTrip(m_selectedTripId)
            ))
    );

    m_monthSummaryLabel->setText(
        tr("Miesiąc: %1")
            .arg(formatTotals(
                m_manager.totalsForMonth(
                    today.year(),
                    today.month()
                )
            ))
    );

    m_yearSummaryLabel->setText(
        tr("Rok: %1")
            .arg(formatTotals(
                m_manager.totalsForYear(today.year())
            ))
    );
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

#endif

#include "TravelView.moc"
