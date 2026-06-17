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
#ifndef BARCHARTFACTORY_H
#define BARCHARTFACTORY_H

#include "chartfactory.h"
#include <QtCharts/QBarSeries>
#include <QBarCategoryAxis>
#include <QtCharts/QBarSet>
#include <QtCharts/QValueAxis>
#include <QToolTip>
#include <QGraphicsView>
#include <deque>

class BarChartFactory : public ChartFactory
{
    Q_OBJECT
private:
    QBarCategoryAxis *axisX;
    QValueAxis *axisY;
    QMap<QBarSet*, QRectF> barSetRects; // Store bounding rectangles of bar sets
    std::deque<qint64> historicalBarTimes;

private slots:
    void handleHovered(bool isHovered, int index);

public:
    BarChartFactory(Configuration config);
    void updateData(std::unordered_map<int, std::unordered_map<std::string, float>> UNIX_CPU_usage_map) override;
    void drawChart() override;
    void handleTooltip(const QString &tooltipText);

signals:
    void tooltipRequested(const QString &text);
};

#endif // BARCHARTFACTORY_H
