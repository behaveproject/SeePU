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
#include "piechartfactory.h"

PieChartFactory::PieChartFactory(Configuration config) : ChartFactory(config)
{
    this->type = config.getValue("Feedback_type");
    //axisX = new QBarCategoryAxis;
    //axisY = new QValueAxis();
    //this->getChart()->addAxis(axisX, Qt::AlignBottom);
    //this->getChart()->addAxis(axisY, Qt::AlignLeft);
    qDebug() << "Created Pie chart";
}

void PieChartFactory::updateData(std::unordered_map<int, std::unordered_map<std::string, float>> UNIX_CPU_usage_map)
{
    if(this->type == "Desegregated")
    {
        //qDebug() << "Loading data into desegregated feedback";
        //QMap<long long int, QMap<QString, double>> unix_PROCESS_VALUE
        for (const auto& entry : UNIX_CPU_usage_map)
        {
            long long int unix = entry.first;
            QMap<QString, double> process_value;
            for (const auto& data : UNIX_CPU_usage_map[unix])
            {
                QString processName = QString::fromStdString(data.first);
                double processValue = data.second;
                process_value[processName]=processValue;
            }
            this->unix_PROCESS_VALUE[unix*1000]=process_value;
        }
        // Remove data older than n minutes
        QDateTime currentTime = QDateTime::currentDateTime();
        QList<double> keysToRemove;
        for (auto it = unix_PROCESS_VALUE.begin(); it != unix_PROCESS_VALUE.end(); ++it) {
            QDateTime entryDateTime = QDateTime::fromMSecsSinceEpoch(it.key());
            if (currentTime.secsTo(entryDateTime) < -60 * config.getDoubleValue("IntervalWindow(min)"))
            {
                qDebug() << "Removing data from map " << it.key(); // REMOVE
                keysToRemove.append(it.key());
            }
        }
        // Remove old entries
        for (double key : keysToRemove) {
            unix_PROCESS_VALUE.remove(key);
        }
        this->getChart()->removeAllSeries();
        QPieSeries *pieSeries = new QPieSeries();
        QList<QPair<QString, double>> topProcesses = findTopNProcesses(unix_PROCESS_VALUE,config.getDoubleValue("DesegregationAmount"));
        for (int i = 0; i < qMin(static_cast<int>(config.getDoubleValue("DesegregationAmount")), topProcesses.size()); ++i) {
            QString processName = topProcesses.at(i).first;
            double sumProcessValue = 0;
            for (auto it = unix_PROCESS_VALUE.begin(); it != unix_PROCESS_VALUE.end(); ++it) {
                sumProcessValue += it.value().value(processName, 0.0);
            }
            // Create a pie series
            qDebug() << processName << " : " << sumProcessValue;
            QPieSlice *slice;
            if(processName!="<Unknown>")
            {
                slice = new QPieSlice(processName,sumProcessValue);
            }
            else
            {
                slice = new QPieSlice("Unknown",sumProcessValue);
            }
            QColor color = this->getPenColor(processName).color();
            QBrush brush(color);
            slice->setBrush(brush);
            pieSeries->append(slice);
        }
        this->getChart()->addSeries(pieSeries);
    }
    drawChart();
}

void PieChartFactory::drawChart()
{
    for (QAbstractSeries *series : this->getChart()->series()) {
        // Check if the series is a QPieSeries
        if (QPieSeries *pieSeries = qobject_cast<QPieSeries *>(series))
        {
            connect(pieSeries, &QPieSeries::hovered, this, &PieChartFactory::handleHovered);
        }
    }
};

void PieChartFactory::handleHovered(QPieSlice *slice, bool isHovered) {
    // Check if the slice is being hovered over
    if (isHovered) {
        slice->setExploded(true);
        slice->setExplodeDistanceFactor(0.2);
        qreal percentage = (slice->percentage() * 100);
        // Store the original label value
        originalLabel = slice->label();
        // Update the label to display the percentage value
        slice->setLabel(QString("%1%").arg(percentage));
        slice->setLabelColor(Qt::white);
        slice->setLabelPosition(QPieSlice::LabelInsideHorizontal);
        slice->setLabelVisible(true);
    } else
    {
        slice->setLabel(originalLabel); // Revert to original label
        slice->setLabelVisible(false);
    }
}
