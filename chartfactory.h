/*
 * Copyright (c) 2024-2026, Thomas Zaragoza, Université de Pau et des Pays de l'Adour.
 * All rights reserved. This program and the accompanying materials
 * are made available under the terms of the
 * GNU General Public License v3.0 only (GPL-3.0-only)
 * which accompanies this distribution, and is available at
 * https://www.gnu.org/licenses/gpl-3.0.en.html
 *
 * Author : Thomas Zaragoza
 */
#ifndef CHARTFACTORY_H
#define CHARTFACTORY_H

#include <QtCharts/QChart>
#include <QLineSeries>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QTimer>
#include "configuration.h"
#include <QMap>
#include <QPen>
#include <QString>
#include <QColor>
#include <QRandomGenerator>
#include <QGraphicsLayout>
#include <QWidget>
#include <cmath>

class ChartFactory : public QWidget
{
    Q_OBJECT
public:
    ChartFactory(Configuration config);
    virtual ~ChartFactory();
    QChart* getChart();
    virtual void updateData(std::unordered_map<int, std::unordered_map<std::string, float>> UNIX_CPU_usage_map) = 0;
    virtual void drawChart() = 0;

private:
    QChart* chart;

protected:
    Configuration config;
    //Feedback variables
    std::string type;
    //Data variables
    QMap<long long int, QMap<QString, double>> unix_PROCESS_VALUE; // For mapping desegregated data
    QList<QPair<QString, double>> findTopNProcesses(const QMap<long long int, QMap<QString, double>>& data, double n);
    //Graphic variables
    QVector<QColor> predefinedColors;
    QMap<QString, QPen> colorMap;
    QVector<QColor> generateContrastedColors();
    QColor generateUniqueColor();
    QPen getPenColor(const QString& processName);

};
#endif // CHARTFACTORY_H
