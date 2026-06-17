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

#ifndef PIECHARTFACTORY_H
#define PIECHARTFACTORY_H

#include "chartfactory.h"
#include <QtCharts/QPieSeries>

class PieChartFactory : public ChartFactory
{
private:
    QString originalLabel;

private slots:
    void handleHovered(QPieSlice *slice, bool isHovered);

public:
    PieChartFactory(Configuration config);
    void updateData(std::unordered_map<int, std::unordered_map<std::string, float>> UNIX_CPU_usage_map) override;
    void drawChart() override;
};


#endif // PIECHARTFACTORY_H
