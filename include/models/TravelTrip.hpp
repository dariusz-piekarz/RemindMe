#pragma once

#include <QDate>
#include <QDateTime>
#include <QString>
#include <QUuid>
#include <QVector>

struct TravelPhoto
{
    QUuid id = QUuid::createUuid();
    QString filePath;
    QString caption;
    QDateTime capturedAt;
    double latitude = 0.0;
    double longitude = 0.0;
    bool approximate = false;
    QString note;
    QString costCategory;
    double costAmount = 0.0;
    QString costCurrency = "PLN";
    QDate costDate;
};

struct TravelExpense
{
    QUuid id = QUuid::createUuid();
    QString category;
    QString description;
    double amount = 0.0;
    QString currency = "PLN";
    QDate date;
};

struct TravelNote
{
    QUuid id = QUuid::createUuid();
    QString text;
    QDateTime dateTime;
};

struct TravelTrip
{
    QUuid id = QUuid::createUuid();
    QString name;
    QString note;
    QDate startDate;
    QDate endDate;
    QVector<TravelPhoto> photos;
    QVector<TravelExpense> expenses;
    QVector<TravelNote> notes;
};
