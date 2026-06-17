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

#include "barchartfactory.h"
#include "configuration.h"

BarChartFactory::BarChartFactory(Configuration config) : ChartFactory(config)
{
    this->type = config.getValue("Feedback_type");
    this->setFocus();
    axisX = new QBarCategoryAxis;
    axisY = new QValueAxis();
    this->getChart()->addAxis(axisX, Qt::AlignBottom);
    this->getChart()->addAxis(axisY, Qt::AlignLeft);
    this->getChart()->legend()->setAlignment(Qt::AlignBottom);
    this->getChart()->setContentsMargins(-30, -30, -30, -30);


    connect(this, &BarChartFactory::tooltipRequested, this, &BarChartFactory::handleTooltip);
}

void BarChartFactory::updateData(std::unordered_map<int, std::unordered_map<std::string, float>> UNIX_CPU_usage_map)
{
    if(this->type == "Historical")
    {
        QLineSeries* aggregatedSeries = new QLineSeries;
        std::map<int, double> aggregatedData;
        for (const auto& entry : UNIX_CPU_usage_map)
        {
            long long int unix = entry.first;
            aggregatedData[unix]=0;
            for (const auto& data : UNIX_CPU_usage_map[unix]) {
                //std::string processName = data.first;
                double processValue = data.second;
                aggregatedData[unix] += processValue;
            }
        }
        for (const auto& entry : aggregatedData){
            long long int unix = entry.first;
            double aggregatedValue = entry.second;
            aggregatedSeries->append(unix*1000, aggregatedValue);
        }
        if(this->getChart()->series().empty())
        {
            // Create a bar series
            QBarSeries *barSeries = new QBarSeries;

            QBarSet *barSet = new QBarSet("Energy Consumption");

            QStringList timeLabels;  // To store time labels

            foreach (const QPointF &point, aggregatedSeries->points()) {
                qint64 unixTime = static_cast<qint64>(point.x());

                // Convert Unix timestamp to QDateTime and format it as "hh:mm:ss"
                QDateTime dateTime = QDateTime::fromMSecsSinceEpoch(unixTime);
                QString timeLabel = dateTime.toString("hh:mm:ss");

                barSet->append(point.y());  // Use y-value as energy consumption
                historicalBarTimes.push_back(unixTime);
                timeLabels << timeLabel;
            }

            barSeries->append(barSet);
            this->getChart()->addSeries(barSeries);

            // Assuming you have QBarCategoryAxis for the X-axis
            axisX->append(timeLabels);
            barSeries->attachAxis(axisX);
        }
        else
        {
            // Assuming there's only one series already attached to the chart
            QBarSeries *existingSeries = qobject_cast<QBarSeries*>(this->getChart()->series().first());
            if (existingSeries) {
                QBarSet *barSet = existingSeries->barSets().at(0); // Assuming only one bar set
                QStringList timeLabels;

                foreach (const QPointF &point, aggregatedSeries->points()) {
                    qint64 unixTime = static_cast<qint64>(point.x());
                    QDateTime dateTime = QDateTime::fromMSecsSinceEpoch(unixTime);
                    QString timeLabel = dateTime.toString("hh:mm:ss");

                    // Check if the time label already exists in the X-axis categories
                    if (!axisX->categories().contains(timeLabel)) {
                        barSet->append(point.y());
                        historicalBarTimes.push_back(unixTime);
                        timeLabels << timeLabel;
                    }
                }
                // Update X-axis categories
                axisX->append(timeLabels);

                const qint64 timeThreshold = QDateTime::currentMSecsSinceEpoch() -
                                             static_cast<qint64>(60000 * config.getDoubleValue("IntervalWindow(min)"));
                while (!historicalBarTimes.empty() && historicalBarTimes.front() < timeThreshold && barSet->count() > 0) {
                    const QString categoryToRemove = axisX->categories().isEmpty()
                                                         ? QString()
                                                         : axisX->categories().first();
                    barSet->remove(0);
                    historicalBarTimes.pop_front();
                    if (!categoryToRemove.isEmpty()) {
                        axisX->remove(categoryToRemove);
                    }
                }
            }
        }
        delete aggregatedSeries;
    }
    else if (this->type == "Desegregated")
    {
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
                keysToRemove.append(it.key());
            }
        }
        // Remove old entries
        for (double key : keysToRemove) {
            unix_PROCESS_VALUE.remove(key);
        }
        this->getChart()->removeAllSeries();
        // Create a bar series
        QBarSeries *barSeries = new QBarSeries;

        QList<QPair<QString, double>> topProcesses = findTopNProcesses(unix_PROCESS_VALUE,config.getDoubleValue("DesegregationAmount"));
        for (int i = 0; i < qMin(static_cast<int>(config.getDoubleValue("DesegregationAmount")), topProcesses.size()); ++i) {
            QString processName = topProcesses.at(i).first;
            QBarSet *barSet = new QBarSet(processName);
            QColor color = this->getPenColor(processName).color();
            QBrush brush(color);
            barSet->setBrush(brush);
            // Iterate over unix_PROCESS_VALUE and add data to the series
            double sumProcessValue = 0;
            for (auto it = unix_PROCESS_VALUE.begin(); it != unix_PROCESS_VALUE.end(); ++it) {
                sumProcessValue += it.value().value(processName, 0.0);
            }
            barSet->append(sumProcessValue);
            barSeries->append(barSet);
        }
        this->getChart()->addSeries(barSeries);
    }
    else
    {
        qDebug()<<"Error creating BarChart : Unknown feedback type '"+this->type+"'";
    }
    drawChart();
}

void BarChartFactory::drawChart()
{
    if(this->type == "Historical")
    {
        QList<QAbstractAxis*> axes = this->getChart()->axes();
        QValueAxis *axisY = nullptr;
        for (QAbstractAxis* axis : axes)
        {
            if (axis->orientation() == Qt::Horizontal)
            {
                axisX = qobject_cast<QBarCategoryAxis*>(axis);
            }
            else if (axis->orientation() == Qt::Vertical)
            {
                axisY = qobject_cast<QValueAxis*>(axis);
            }
        }
        QBarSeries *existingSeries = qobject_cast<QBarSeries*>(this->getChart()->series().first());
        QList<QBarSet *> barSets = existingSeries->barSets();
        if (!barSets.isEmpty()) {
            QBarSet *barSet = barSets.first();
            double maxY = 0.0;
            for (int i = 0; i < barSet->count(); ++i) {
                double value = barSet->at(i);
                if (value > maxY) {
                    maxY = value;
                }
            }
            if (axisY && axisX) {
                axisY->setRange(0.0, maxY > 0.0 ? maxY : 1.0);
                axisX->setTitleText("Time");
                axisY->setTitleText("mWh");
                //axisY->setTitleText("CPU %");
            }
            else
            {
                qDebug() << "Error: axisY or axisX is null!";
                return;
            }
            this->getChart()->legend()->setVisible(false);
        }
        else
        {
            qDebug() << "Error: No bar sets found in the series!";
            return;
        }
    }
    else if (this->type == "Desegregated")
    {
        for (QAbstractSeries *series : this->getChart()->series()) {
            // Check if the series is a QBarSeries
            if (QBarSeries *barSeries = qobject_cast<QBarSeries *>(series)) {
                connect(barSeries, &QBarSeries::hovered, this, &BarChartFactory::handleHovered);
            }
        }
        QList<QAbstractAxis*> axes = this->getChart()->axes();
        //QDateTimeAxis *axisX = nullptr;
        QValueAxis *axisY = nullptr;
        for (QAbstractAxis* axis : axes)
        {
            /*
            if (axis->orientation() == Qt::Horizontal)
            {
                axisX = qobject_cast<QDateTimeAxis*>(axis);
            }
            else
            */
            if (axis->orientation() == Qt::Vertical)
            {
                axisY = qobject_cast<QValueAxis*>(axis);
            }
        }
        QBarSeries *existingSeries = qobject_cast<QBarSeries*>(this->getChart()->series().first());
        QList<QBarSet *> barSets = existingSeries->barSets();
        if (!barSets.isEmpty())
        {
            double maxY = 0.0;
            for (QBarSet* barSet : barSets) {
                for (int i = 0; i < barSet->count(); ++i) {
                    const double value = barSet->at(i);
                    if (value > maxY) {
                        maxY = value;
                    }
                }
            }
            if (axisY)
            {
                axisY->setRange(0.0, maxY > 0.0 ? maxY : 1.0);
                axisY->setTitleText("mWh");
                //axisY->setTitleText("Avg. CPU %");
            }
            else
            {
                qDebug() << "Error: Y-axis (axisX) not found!";
            }
        } else
        {
            qDebug() << "Error: No bar sets found in the series!";
            return;
        }
    }
}

void BarChartFactory::handleHovered(bool isHovered, int index) {
    Q_UNUSED(index);
    QBarSet *barSet = qobject_cast<QBarSet *>(sender());
    if (isHovered && barSet) {
        // Display tooltip with bar name
        emit tooltipRequested(barSet->label());
    } else {
        // Hide tooltip when no longer hovering
        emit tooltipRequested("");
    }
}

void BarChartFactory::handleTooltip(const QString &tooltipText)
{
    QToolTip::showText(QCursor::pos(), tooltipText);
}
