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

#include "notificationmanager.h"
#include "applicationpaths.h"

NotificationManager::NotificationManager(const Configuration &config, QObject *parent) : QObject(parent), config(config) {
    QString imagePath = ApplicationPaths::image("Icon_mini.ico");
    QIcon icon(imagePath);
    // Check if the icon was loaded successfully
    if (icon.isNull()) {
        qDebug() << "Failed to load icon!";
    } else {
        //qDebug() << "Icon loaded successfully!";
        trayIcon.setIcon(icon);
    }
    trayIcon.show();
    // Create a menu for the system tray icon
    QMenu *trayIconMenu = new QMenu();
    QAction *quitAction = new QAction("Quit", this);
    if(!(config.getBooleanValue("Forced_feedback") || config.getBooleanValue("Monitoring_only")))
    {
        QAction *openAction = new QAction("Open", this);
        trayIconMenu->addAction(openAction);
        connect(openAction, &QAction::triggered, this, &NotificationManager::handleOpenAction);
    }
    trayIconMenu->addAction(quitAction);

    // Set the menu for the system tray icon
    trayIcon.setContextMenu(trayIconMenu);

    lowerBrightnessTimer = new QTimer(this);
    connect(lowerBrightnessTimer, &QTimer::timeout, this, &NotificationManager::lowerBrightnessStep);

    increaseBrightnessTimer = new QTimer(this);
    connect(increaseBrightnessTimer, &QTimer::timeout, this, &NotificationManager::increaseBrightnessStep);

    // Connect signals and slots
    connect(quitAction, &QAction::triggered, this, &NotificationManager::handleQuitAction);  
    connect(&trayIcon, &QSystemTrayIcon::activated, this, &NotificationManager::handleTrayIconActivation);

}

NotificationManager& NotificationManager::getInstance(Configuration config)
{
    static NotificationManager instance(config);
    return instance;
}

bool NotificationManager::showNotification(const QString &title, const QString &message, const QString type) {

    time_t currentTime = time(nullptr);
    std::string event = std::to_string(currentTime) + ";Notification requested\n";
    send_data_to_output("eventLog",event);

    if(type=="surge")
    {
        if (!QSystemTrayIcon::isSystemTrayAvailable() || !QSystemTrayIcon::supportsMessages() || !trayIcon.isVisible()) {
            send_data_to_output("eventLog", std::to_string(time(nullptr)) + ";Notification unavailable\n");
            return false;
        }
        QString imagePath = ApplicationPaths::image("surge_mini.ico");
        QIcon icon(imagePath);
        trayIcon.showMessage(title, message, icon, 5000);
        send_data_to_output("eventLog", std::to_string(time(nullptr)) + ";Notification dispatched\n");
        return true;
    }
    else if(type=="interval")
    {
        send_data_to_output("eventLog", std::to_string(time(nullptr)) + ";Notification unavailable\n");
        return false;
    }
    else if(type=="surge_lumos")
    {
        const bool adjusted = adjustBrightness();
        send_data_to_output("eventLog", std::to_string(time(nullptr)) + (adjusted ? ";Notification dispatched\n" : ";Notification unavailable\n"));
        return adjusted;
    }
    else if(type=="audio" || type=="Audio")
    {
        if (!QSystemTrayIcon::isSystemTrayAvailable() || !QSystemTrayIcon::supportsMessages() || !trayIcon.isVisible()) {
            send_data_to_output("eventLog", std::to_string(time(nullptr)) + ";Notification unavailable\n");
            return false;
        }
        trayIcon.showMessage(title, "Audio notifications are not included in this open-source release.", QSystemTrayIcon::Warning, 5000);
        send_data_to_output("eventLog", std::to_string(time(nullptr)) + ";Notification dispatched\n");
        return true;
    }
    else
    {
        if (!QSystemTrayIcon::isSystemTrayAvailable() || !QSystemTrayIcon::supportsMessages() || !trayIcon.isVisible()) {
            send_data_to_output("eventLog", std::to_string(time(nullptr)) + ";Notification unavailable\n");
            return false;
        }
        trayIcon.showMessage(title, message, QSystemTrayIcon::Warning, 5000);
        send_data_to_output("eventLog", std::to_string(time(nullptr)) + ";Notification dispatched\n");
        return true;
    }
}

void NotificationManager::handleOpenAction()
{
    emit signalShow();;
}

void NotificationManager::handleTrayIconActivation(QSystemTrayIcon::ActivationReason reason)
{
    if (reason == QSystemTrayIcon::DoubleClick)
    {
        emit signalShow();
    }
}

bool NotificationManager::adjustBrightness() {
    qDebug("Gradually lowering brightness");
    lowerBrightnessValue = 100;
    increaseBrightnessValue = 50;
    increaseBrightnessTimer->stop();
    if (!setBrightness(lowerBrightnessValue)) {
        return false;
    }
    --lowerBrightnessValue;
    lowerBrightnessTimer->start(100); // Start lowering brightness
    return true;
}

void NotificationManager::lowerBrightnessStep() {
    if (lowerBrightnessValue >= 50) {
        setBrightness(lowerBrightnessValue);
        --lowerBrightnessValue;
    } else {
        lowerBrightnessTimer->stop(); // Stop the timer once brightness reaches 50
        QTimer::singleShot(2000, this, &NotificationManager::startIncreaseBrightnessTimer);
    }
}

void NotificationManager::increaseBrightnessStep() {
    if (increaseBrightnessValue <= 100) {
        setBrightness(increaseBrightnessValue);
        ++increaseBrightnessValue;
    } else {
        increaseBrightnessTimer->stop(); // Stop the timer once brightness reaches 100
    }
}

void NotificationManager::startIncreaseBrightnessTimer() {
    increaseBrightnessTimer->start(100); // Start increasing brightness after a delay
}

bool NotificationManager::setBrightness(int brightness) {
    HDC hScreenDC = GetDC(NULL); // Get handle to the screen device context
    if (hScreenDC == NULL) {
        qDebug() << "Failed to get screen device context";
        return false;
    }

    // Normalize brightness value (0-100) to (0-255)
    WORD gammaRamp[3][256];
    WORD normalizedBrightness = brightness * 65535 / 100; // Scale brightness to 0-65535 range

    for (int i = 0; i < 256; i++) {
        gammaRamp[0][i] = gammaRamp[1][i] = gammaRamp[2][i] = (WORD)(i * normalizedBrightness / 255);
    }

    // Set the gamma ramp for the screen
    BOOL result = SetDeviceGammaRamp(hScreenDC, gammaRamp);
    if (!result) {
        qDebug() << "Failed to set screen brightness. Error code";
    }
    ReleaseDC(NULL, hScreenDC); // Release the screen device context
    return result;
}

void NotificationManager::handleQuitAction()
{
    emit quitApplication();
}
