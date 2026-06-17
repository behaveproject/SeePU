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
#ifndef LINECHARTFACTORY_H
#define LINECHARTFACTORY_H

#include "chartfactory.h"
#include <QtCharts/QLineSeries>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QValueAxis>

class LineChartFactory : public ChartFactory
{
private:
    QDateTimeAxis *axisX;
    QValueAxis *axisY;
    QLineSeries* historicalLine;

public:
    LineChartFactory(Configuration config);
    void updateData(std::unordered_map<int, std::unordered_map<std::string, float>> UNIX_CPU_usage_map) override;
    void drawChart() override;
};

#endif // LINECHARTFACTORY_H
