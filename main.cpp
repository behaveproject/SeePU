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

#include "mainwindow.h"
#include "configuration.h"
#include "chartfactorymanager.h"

#include <QLockFile>
#include <QDir>
#include <QMessageBox>
#include <QApplication>
#include <QColor>
#include <QPalette>
#include <QStyleFactory>

namespace {
void applyLightTheme(QApplication &app)
{
    app.setStyle(QStyleFactory::create("Fusion"));

    QPalette palette;
    palette.setColor(QPalette::Window, QColor(240, 240, 240));
    palette.setColor(QPalette::WindowText, Qt::black);
    palette.setColor(QPalette::Base, Qt::white);
    palette.setColor(QPalette::AlternateBase, QColor(245, 245, 245));
    palette.setColor(QPalette::ToolTipBase, Qt::white);
    palette.setColor(QPalette::ToolTipText, Qt::black);
    palette.setColor(QPalette::Text, Qt::black);
    palette.setColor(QPalette::Button, QColor(240, 240, 240));
    palette.setColor(QPalette::ButtonText, Qt::black);
    palette.setColor(QPalette::BrightText, Qt::red);
    palette.setColor(QPalette::Highlight, QColor(0, 120, 215));
    palette.setColor(QPalette::HighlightedText, Qt::white);

    app.setPalette(palette);
}
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    applyLightTheme(a);

    // Create a lock file
    QString lockFilePath = QDir::temp().filePath("myApp.lock");
    QLockFile lockFile(lockFilePath);
    if (!lockFile.tryLock(100)) { // Timeout in milliseconds
        // Check if the application is being reloaded
        if (QCoreApplication::arguments().contains("--reload")) {
            // If reloading, continue execution without showing the warning
        } else {
            QMessageBox::critical(nullptr, "Error", "Another instance is already running.");
            return 1;
        }
    }

    //Open config file
    //QString configFilePath = QDir(exeDirPath).filePath("config");
    //Configuration config(configFilePath.toStdString());
    Configuration config;

    MainWindow w;
    if(!config.getBooleanValue("Monitoring_only"))
    {
        w.show();
    }
    return a.exec();
}
