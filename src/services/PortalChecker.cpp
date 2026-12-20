#include "services/PortalChecker.hpp"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

PortalChecker::PortalChecker(QObject *parent)
    : QObject(parent),
      m_network(new QNetworkAccessManager(this))
{
    m_timeoutTimer.setSingleShot(true);

    connect(
        &m_timeoutTimer,
        &QTimer::timeout,
        this,
        [this]() {
            if (m_reply) {
                m_reply->abort();
            }
        }
    );
}

void PortalChecker::check(
    const QVector<PortalSource> &sources)
{
    if (m_checking) {
        return;
    }

    m_queue = sources;
    m_index = 0;
    m_checking = true;
    checkNext();
}

void PortalChecker::checkNext()
{
    if (m_index >= m_queue.size()) {
        m_checking = false;
        m_queue.clear();
        emit checkFinished();
        return;
    }

    const PortalSource source =
        m_queue[m_index++];

    if (!source.enabled ||
        source.searchPhrase.trimmed().isEmpty()) {
        checkNext();
        return;
    }

    QNetworkRequest request(
        QUrl(source.url)
    );
    request.setRawHeader(
        "User-Agent",
        "RemindMe/1.0"
    );

    m_reply = m_network->get(request);

    connect(
        m_reply,
        &QNetworkReply::finished,
        this,
        [this, source]() {
            auto *reply = m_reply;

            if (!reply) {
                return;
            }

            m_timeoutTimer.stop();

            if (reply->error() ==
                QNetworkReply::NoError) {
                const QString page =
                    QString::fromUtf8(
                        reply->readAll()
                    );

                if (page.contains(
                        source.searchPhrase,
                        Qt::CaseInsensitive)) {
                    emit matchFound(
                        source.name,
                        source.searchPhrase
                    );
                }
            }

            reply->deleteLater();
            m_reply = nullptr;
            checkNext();
        }
    );

    m_timeoutTimer.start(15000);
}
