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
#ifndef CHARTFACTORYMANAGER_H
#define CHARTFACTORYMANAGER_H

#include <map>
#include "chartfactory.h"
#include "configuration.h"
#include "monitoring/ProcessInfoGatherer.h"
#include "monitoring/SystemInfoGatherer.h"
#include "monitoring/datalogger.h"
#include "monitoring/EnergyGatherer.h"
#include <ranges>
#include <windows.h>
#include <QTimer>
#include "linechartfactory.h"
#include "barchartfactory.h"
#include "piechartfactory.h"
#include <string>
#include <map>
#include <unordered_map>
#include <notificationmanager.h>
#include <deque>
#include <memory>

class Configuration;

class ChartFactoryManager : public QObject{
    Q_OBJECT
public:
    ChartFactoryManager(Configuration config,NotificationManager* notificationManager);
    ~ChartFactoryManager();

    ChartFactory* getChartFactory();

private slots :
    void fetchData();
    void activeWindow();

signals :
    void cpuUsageStateChanged(int state);
    void metaphorUpdate(float total);
    void reloadRequested();

private:
    std::map<std::string, std::unique_ptr<ChartFactory>> factories;
    Configuration config;
    QTimer* cpuMonitoringTimer;
    QTimer* activeWindowTimer;
    //Notifications
    QDateTime lastNotification;
    float lastSurge= 0.00;
    float interval = 0.00;
    bool ignoreFirstMeasure = true;
    //-------------------------
    NotificationManager* nm;

    double injunctive_slow;
    double injunctive_stop;

    static constexpr double kInfinity = std::numeric_limits<double>::infinity();
    int current_day = -1;
    // Define a vector to store string to UNIX time mappings
    std::vector<std::pair<std::string, time_t>> activeProcess_Timestamp;
    std::vector<std::pair<std::string, time_t>> activeWindow_Timestamp;
    //
    std::unordered_map<int, std::unordered_map<std::string, float>> UNIX_CPU_usage_map;
    std::unordered_map<int, std::unordered_map<std::string, float>> UNIX_CPUEnergy_map;
    std::unordered_map<std::string, float> CPU_usage_map;
    std::unordered_map<std::string, float> CPU_energy_map;
    std::unordered_map<std::string, int> process_name_count_map;
    std::unordered_map<std::string, bool> process_active;

    std::string highestConsuming(std::deque<std::unordered_map<int, std::unordered_map<std::string, float>>> historicalDataBuffer);

    void updateCharts(std::unordered_map<int, std::unordered_map<std::string, float>> UNIX_CPU_usage_map);
    void send_notifications(std::unordered_map<int, std::unordered_map<std::string, float>> UNIX_CPU_usage_map,float totalCPU_Usage);
    unsigned int floating_average_window;
    unsigned int timeBetweenNotifications;

    std::deque<std::unordered_map<int, std::unordered_map<std::string, float>>> historicalDataBuffer;
    float movingAverage=-1;
    float plateau=-1;
    void updateDataBuffer(std::unordered_map<int, std::unordered_map<std::string, float>> UNIX_CPU_usage_map);
    void updateHistoricalDataBuffer(const std::unordered_map<int, std::unordered_map<std::string, float>>& data);
    void initializeCharts();
    float  calculateMovingAverage(std::deque<std::unordered_map<int, std::unordered_map<std::string, float>>> historicalDataBuffer);

    void record_measurements(
        std::unordered_map<std::string, float>& cpu_usage_map,
        const std::string& name,
        std::unordered_map<std::string, int>& process_name_count_map,
        float process_cpu_usage,
        std::unordered_map<std::string, bool>& process_active,
        std::vector<std::string> activeProcess
        );
};

#endif // CHARTFACTORYMANAGER_H
