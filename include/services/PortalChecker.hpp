#pragma once

#include "models/PortalSource.hpp"

#include <QObject>
#include <QTimer>
#include <QVector>

class QNetworkAccessManager;
class QNetworkReply;

class PortalChecker final : public QObject
{
    Q_OBJECT

public:
    explicit PortalChecker(QObject *parent = nullptr);

    void check(const QVector<PortalSource> &sources);

signals:
    void matchFound(
        const QString &portalName,
        const QString &searchPhrase
    );
    void checkFinished();

private:
    void checkNext();

    QNetworkAccessManager *m_network = nullptr;
    QNetworkReply *m_reply = nullptr;
    QTimer m_timeoutTimer;
    QVector<PortalSource> m_queue;
    int m_index = 0;
    bool m_checking = false;
};
