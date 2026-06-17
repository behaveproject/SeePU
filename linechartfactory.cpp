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

#include "linechartfactory.h"
#include "configuration.h"
#include <string>

LineChartFactory::LineChartFactory(Configuration config) : ChartFactory(config)
{
    this->type = config.getValue("Feedback_type");
    this->historicalLine = new QLineSeries();
    axisX = new QDateTimeAxis();
    axisY = new QValueAxis();
    axisX->setVisible(true); // Make sure X-axis is visible
    axisY->setVisible(true); // Make sure Y-axis is visible
    this->getChart()->addAxis(axisX, Qt::AlignBottom);
    this->getChart()->addAxis(axisY, Qt::AlignLeft);

    // Adjust margins and spacing
    this->getChart()->legend()->setAlignment(Qt::AlignTop);
    this->getChart()->layout()->setContentsMargins(0, 0, 0, 0); // Set all margins to 0
}

void LineChartFactory::updateData(std::unordered_map<int, std::unordered_map<std::string, float>> UNIX_CPU_usage_map)
{
    if(this->type == "Historical")
    {
        QLineSeries* aggregatedSeries = new QLineSeries;
        std::map<int, double> aggregatedData;
        for (const auto& entry : UNIX_CPU_usage_map)
        {
            long long int unix = entry.first;
            //qDebug() << "Aggregating for UNIX : " + std::to_string(unix);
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
            //qDebug() <<  "Unix : "+ std::to_string(unix*1000) + " | Value : " + std::to_string(aggregatedValue);
            aggregatedSeries->append(unix*1000, aggregatedValue);
        }

        //Creating initial series
        if(this->getChart()->series().empty())
        {
            //qDebug() << "Creating initial Series";
            this->historicalLine=aggregatedSeries;
            QPen pen = this->historicalLine->pen();
            pen.setWidth(2);
            // Enable spline interpolation
            aggregatedSeries->setUseOpenGL(true); // Enable OpenGL acceleration for smoother rendering (optional)
            aggregatedSeries->setPointsVisible(true); // Show data points (optional)
            aggregatedSeries->setPointLabelsVisible(true); // Show data point labels (optional)
            aggregatedSeries->setPointLabelsFormat(QStringLiteral("@yPoint")); // Format for data point labels (optional)
            aggregatedSeries->setPointLabelsColor(Qt::black); // Color for data point labels (optional)
            this->historicalLine->setPen(pen);
            this->getChart()->addSeries(historicalLine);

        }
        else
        {
            QVector<QPointF> newPoints = aggregatedSeries->points();
            foreach (const QPointF &point, newPoints)
            {
                this->historicalLine->append(point);
            }
            // Define the threshold for the time limit (in milliseconds)
            qint64 timeThreshold = QDateTime::currentMSecsSinceEpoch() - (60000 * config.getDoubleValue("IntervalWindow(min)"));
            QList<QPointF> historicalPoints = historicalLine->points();
            while (!historicalPoints.isEmpty() && historicalPoints.first().x() < timeThreshold) {
                historicalLine->remove(0);
                historicalPoints.removeFirst();
            }
            delete aggregatedSeries;
        }
    }
    else if (this->type == "Desegregated")
    {
        for (const auto& entry : UNIX_CPU_usage_map)
        {
            long long int unix = entry.first;
            QMap<QString, double> process_value;
            //qDebug() << "At UNIX(s) time : "<<unix;
            for (const auto& data : UNIX_CPU_usage_map[unix])
            {
                QString processName = QString::fromStdString(data.first);
                double processValue = data.second;
                process_value[processName]=processValue;
                //qDebug() <<  processName <<" : "<<processValue;
            }
            //qDebug() << "________________________________";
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

        // Create a list of the top 5 processes based on aggregated values
        QList<QPair<QString, double>> topProcesses = findTopNProcesses(unix_PROCESS_VALUE,config.getDoubleValue("DesegregationAmount"));

        // Create N series and add data to each series
        for (int i = 0; i < qMin(static_cast<int>(config.getDoubleValue("DesegregationAmount")), topProcesses.size()); ++i) {
            QString processName = topProcesses.at(i).first;
            QLineSeries* series = new QLineSeries();
            series->setName(processName);
            series->setPen(this->getPenColor(processName));
            // Enable spline interpolation
            series->setUseOpenGL(true); // Enable OpenGL acceleration for smoother rendering (optional)
            series->setPointsVisible(true); // Show data points (optional)
            series->setPointLabelsVisible(true); // Show data point labels (optional)
            series->setPointLabelsFormat(QStringLiteral("@yPoint")); // Format for data point labels (optional)
            series->setPointLabelsColor(Qt::black); // Color for data point labels (optional)
            // Iterate over unix_PROCESS_VALUE and add data to the series
            for (auto it = unix_PROCESS_VALUE.begin(); it != unix_PROCESS_VALUE.end(); ++it) {
                double unixTime = it.key();
                double processValue = it.value().value(processName, 0.0);
                series->append(unixTime, processValue);
                //qDebug() << "Adding to serie" << processName << " : " << processValue;
            }

            // Add the series to your_chart
            this->getChart()->addSeries(series);
        }
    }

    drawChart();
}

void LineChartFactory::drawChart()
{
    if(this->type == "Historical")
    {
        QList<QAbstractAxis*> axes = this->getChart()->axes();
        QDateTimeAxis *axisX = nullptr;
        QValueAxis *axisY = nullptr;
        for (QAbstractAxis* axis : axes)
        {
            if (axis->orientation() == Qt::Horizontal)
                {
                    axisX = qobject_cast<QDateTimeAxis*>(axis);
                }
            else if (axis->orientation() == Qt::Vertical)
                {
                   axisY = qobject_cast<QValueAxis*>(axis);
                }
        }

        // Check if the X-axis is retrieved successfully
        if (!axisX) {
            qDebug() << "Error: X-axis (axisX) not found!";
        }
        if (!axisY) {
            qDebug() << "Error: Y-axis (axisX) not found!";
        }

        QVector<QPointF> points = this->historicalLine->points();
        if (points.isEmpty())
        {
            qDebug() << "No data points in the series.";
            return;
        }
        long long int minUnixTime = points.first().x();
        long long int maxUnixTime = points.last().x();
        //qDebug() << "axisX" << axisX;
        //qDebug() << "First UNIX(ms) time " << minUnixTime << " which is QDateTime :" << QDateTime::fromMSecsSinceEpoch(minUnixTime);
        //qDebug() << "Last UNIX(ms) time " << maxUnixTime << " which is QDateTime :" << QDateTime::fromMSecsSinceEpoch(maxUnixTime);
        if(axisX && axisY)
        {
            axisX->setRange(QDateTime::fromMSecsSinceEpoch(minUnixTime), QDateTime::fromMSecsSinceEpoch(maxUnixTime));
            axisX->setFormat("hh:mm:ss");  // Set the format to hh:mm:ss
            double maxY = 0.0;
            foreach (const QPointF &point, points){maxY = std::max(maxY, point.y());}
            //qDebug() << "Y range has min : 0 and max : "<< maxY;
            //qDebug() << "X range has min : "<< QDateTime::fromSecsSinceEpoch(minUnixTime) <<" and max : "<< QDateTime::fromSecsSinceEpoch(maxUnixTime);
            axisY->setRange(0.0, maxY > 0.0 ? maxY : 1.0);
            if (!this->historicalLine->attachedAxes().contains(axisX)){this->historicalLine->attachAxis(axisX);
                //qDebug() <<"Attaching axisX";
            }
            if (!this->historicalLine->attachedAxes().contains(axisY)){this->historicalLine->attachAxis(axisY);
                //qDebug() <<"Attaching axisY";
            }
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
    else if (this->type == "Desegregated")
    {
        QList<QAbstractAxis*> axes = this->getChart()->axes();
        QDateTimeAxis *axisX = nullptr;
        QValueAxis *axisY = nullptr;
        for (QAbstractAxis* axis : axes) {
            if (axis->orientation() == Qt::Horizontal) {
                axisX = qobject_cast<QDateTimeAxis*>(axis);
            } else if (axis->orientation() == Qt::Vertical) {
                axisY = qobject_cast<QValueAxis*>(axis);
            }
        }

        // Find max energy consumption
        double maxY = 0.0;
        double minUnixTime = std::numeric_limits<double>::max();
        double maxUnixTime = 0.0;
        QList<QAbstractSeries *> seriesList = this->getChart()->series();
        // Iterate through your line series data to find min and max values
        //qDebug() << seriesList.count() << " series";
        for (int i = 0; i < seriesList.count(); ++i)
        {
            QLineSeries *lineSeries = qobject_cast<QLineSeries *>(seriesList.at(i));
            if (lineSeries)
            {
                // Iterate through each point in the series
                QList<QPointF> points = lineSeries->points();
                for (const QPointF &point : points)
                {
                   if (point.y() > maxY)
                    {
                       maxY = point.y();
                    }
                   if (point.x() > maxUnixTime)
                   {
                        maxUnixTime = point.x();
                   }
                   if (point.x() < minUnixTime)
                   {
                       minUnixTime = point.x();
                   }

                }
            }
        }
        if(axisX && axisY && maxUnixTime > 0.0 && minUnixTime != std::numeric_limits<double>::max())
        {
            // Set the range and format for the axes
            //qDebug() << "axisX" << axisX;
            axisX->setRange(QDateTime::fromMSecsSinceEpoch(minUnixTime), QDateTime::fromMSecsSinceEpoch(maxUnixTime));
            axisX->setFormat("hh:mm:ss");  // Set the format to hh:mm:ss
            //qDebug() << "The yMax is " << maxY;
            axisY->setRange(0, maxY > 0.0 ? maxY : 1.0);

            for (QAbstractSeries *series : seriesList)
            {
                QLineSeries *lineSeries = qobject_cast<QLineSeries*>(series);
                if (lineSeries) {
                    if (!lineSeries->attachedAxes().contains(axisX)) {
                        lineSeries->attachAxis(axisX);
                    }
                    if (!lineSeries->attachedAxes().contains(axisY)) {
                        lineSeries->attachAxis(axisY);
                    }
                }
            }

            axisX->setTitleText("Time");
            axisY->setTitleText("mWh");
            //axisY->setTitleText("Energy consumption (mWh)");
            //axisY->setTitleText("CPU %");
        }
        else
        {
            qDebug() << "Error: axisY or axisX is null!";
            return;
        }
        this->getChart()->legend()->setVisible(true);
    }
}
