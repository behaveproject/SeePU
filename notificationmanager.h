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

#ifndef NOTIFICATIONMANAGER_H
#define NOTIFICATIONMANAGER_H

#include <QObject>
#include <QTimer>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>
#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QThread>
#include "configuration.h"
#include "monitoring/datalogger.h"

class NotificationManager : public QObject {
    Q_OBJECT
public:
    static NotificationManager& getInstance(Configuration config); // Static method to get the singleton instance
    bool showNotification(const QString &title, const QString &message, const QString type);

    // Delete copy constructor and assignment operator to prevent multiple instances
    NotificationManager(const NotificationManager&) = delete;
    NotificationManager& operator=(const NotificationManager&) = delete;

signals:
    void signalShow(); // Signal to indicate tray icon activation
    void quitApplication();

public slots:
    void handleTrayIconActivation(QSystemTrayIcon::ActivationReason reason); // Slot to handle tray icon activation
    void handleOpenAction(); // Slot to handle open feedback through tray icon

private slots :
    void startIncreaseBrightnessTimer(); // Start increasing brightness timer after delay
    void lowerBrightnessStep(); // Decrease brightness step by step
    void increaseBrightnessStep(); // Increase brightness step by step
    bool adjustBrightness(); // Adjust brightness gradually
    void handleQuitAction(); // Quit application

private:
    explicit NotificationManager(const Configuration &config, QObject *parent = nullptr); // Private constructor to prevent direct instantiation
    Configuration config;
    QSystemTrayIcon trayIcon;
    QTimer *lowerBrightnessTimer; // Timer for lowering brightness
    QTimer *increaseBrightnessTimer; // Timer for increasing brightness
    int lowerBrightnessValue = 100;
    int increaseBrightnessValue = 50;

    bool setBrightness(int brightness); // Set screen brightness
};

#endif // NOTIFICATIONMANAGER_H
