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
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QDir>
#include <QCloseEvent>
#include <QScreen>
#include <QLabel>
#include <QGridLayout>
#include "notificationmanager.h"
#include "chartfactorymanager.h"
#include "monitoring/datalogger.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

public slots:
    void unhideWindow(); // Slot to unhide the window
    void quitApplication();

private:
    Ui::MainWindow *ui;
    std::unique_ptr<ChartFactoryManager> cfm;
    void closeEvent(QCloseEvent *event) override;
    void changeEvent(QEvent *event) override;
    void handleCPUUsageStateChanged(int state);
    void metaphorUpdateImage(double consumption);
    void reloadApplication();
    bool shouldIgnoreCloseEvent = false;
    bool forced_feedback;
    bool no_feedback;
    QString exeDirPath;

    int windowWidth;
    int windowHeight;
    QLabel *imageLabel;

    //Metaphors
    std::string metaphorType;
    QGridLayout* GL;
    QLabel* metaphorLabel;
    double totalConsumption=0;
    int numImages=0;
    int numColumns=1;
    int numRows=1;
};
#endif // MAINWINDOW_H
