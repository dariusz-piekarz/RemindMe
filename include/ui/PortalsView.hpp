#pragma once

#include <QWidget>

class PortalManager;
class QComboBox;
class QTableWidget;
class QPushButton;

class PortalsView final : public QWidget
{
    Q_OBJECT

public:
    explicit PortalsView(
        PortalManager &manager,
        QWidget *parent = nullptr
    );

signals:
    void portalsChanged();

private:
    void setupUi();
    void setupConnections();
    void refresh();

    void addSource();
    void editSelectedSource();
    void removeSelectedSource();

    PortalManager &m_manager;
    QComboBox *m_categoryFilter = nullptr;
    QTableWidget *m_table = nullptr;
    QPushButton *m_addButton = nullptr;
    QPushButton *m_editButton = nullptr;
    QPushButton *m_removeButton = nullptr;
};
