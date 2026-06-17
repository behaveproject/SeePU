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

#include "chartfactory.h"

ChartFactory::ChartFactory(Configuration config)
    : chart(new QChart()),
    config(config)
{
    predefinedColors = generateContrastedColors();
}
ChartFactory::~ChartFactory(){
    delete this->chart;
}

QChart* ChartFactory::getChart()
{
    return this->chart;
}

QList<QPair<QString, double>> ChartFactory::findTopNProcesses(const QMap<long long int, QMap<QString, double>>& data, double n) {
    QMap<QString, double> aggregatedValues;
    // Iterate over data and aggregate values for each process
    for (auto it = data.begin(); it != data.end(); ++it) {
        const QMap<QString, double>& processValues = it.value();
        for (auto processIt = processValues.begin(); processIt != processValues.end(); ++processIt) {
            //qDebug() <<"ELSE processValues "<< processIt.key() << " : " << processIt.value();
            //qDebug() << "Type of processIt.value(): " << typeid(processIt.value()).name();
            if (std::isnan(processIt.value())) {
                aggregatedValues[processIt.key()] += 0;
            }
            else
            {
                aggregatedValues[processIt.key()] += processIt.value();
            }
        }
    }
    // Convert the QMap to a list of QPair for easier sorting
    QList<QPair<QString, double>> sortedList;
    for (auto it = aggregatedValues.begin(); it != aggregatedValues.end(); ++it) {
      sortedList.append(qMakePair(it.key(), it.value()));
      // qDebug() << "Finding N : " << it.key() << " - " << it.value();
    }

    // Sort the list based on the aggregated values in descending order
    std::sort(sortedList.begin(), sortedList.end(), [](const QPair<QString, double>& a, const QPair<QString, double>& b) {
        return a.second > b.second;
    });
    //qDebug() << sortedList.mid(0, qMin(static_cast<int>(n), sortedList.size()));
    return sortedList.mid(0, qMin(static_cast<int>(n), sortedList.size()));
}

QColor ChartFactory::generateUniqueColor() {
    if (!colorMap.isEmpty()) {
        // Generate a new color as contrasting as possible
        double maxContrast = 0.0;
        QColor maxContrastColor;

        for (const QColor& existingColor : predefinedColors) {
            double minDistance = std::numeric_limits<double>::max();

            // Calculate distance from each existing color
            for (auto it = colorMap.constBegin(); it != colorMap.constEnd(); ++it) {
                const QPen& existingPen = it.value();
                const QColor& currentColor = existingPen.color();
                // Calculate distance from each existing color
                double distance = qSqrt(qPow(currentColor.red() - existingColor.red(), 2) +
                                        qPow(currentColor.green() - existingColor.green(), 2) +
                                        qPow(currentColor.blue() - existingColor.blue(), 2));
                // Update minimum distance
                if (distance < minDistance) {
                    minDistance = distance;
                }
            }

            // If the minimum distance is greater than the maximum contrast found so far, update the maximum contrast
            if (minDistance > maxContrast) {
                maxContrast = minDistance;
                maxContrastColor = existingColor;
            }
        }

        return maxContrastColor;
    } else {
        // Select a random color from the predefined list
        int index = QRandomGenerator::global()->bounded(predefinedColors.size());
        return predefinedColors.at(index);
    }
}

QPen ChartFactory::getPenColor(const QString& processName) {
    if (colorMap.contains(processName)) {
        return colorMap.value(processName);
    } else {
        // Generate a new color that is not already in use
        QColor newColor = generateUniqueColor();
        QPen pen(newColor);
        colorMap.insert(processName, pen);
        return pen;
    }
}

QVector<QColor> ChartFactory::generateContrastedColors() {
    QVector<QColor> colors;

    // Blues
    for (int i = 0; i < 10; ++i) {
        colors.append(QColor::fromRgb(0, 0, 255 - i * 20)); // Adjust the color code as needed
    }

    // Reds
    for (int i = 0; i < 10; ++i) {
        colors.append(QColor::fromRgb(255 - i * 20, 0, 0)); // Adjust the color code as needed
    }

    // Greens
    for (int i = 0; i < 10; ++i) {
        colors.append(QColor::fromRgb(0, 255 - i * 20, 0)); // Adjust the color code as needed
    }

    return colors;
}
