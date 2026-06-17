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

#include "chartfactorymanager.h"

#include <algorithm>
#include <cmath>

ChartFactoryManager::ChartFactoryManager(Configuration config,NotificationManager* notificationManager) :
    config(config),
    cpuMonitoringTimer(new QTimer(this)),
    activeWindowTimer(new QTimer(this)),
    nm(notificationManager)
{
    floating_average_window = config.getDoubleValue("Notifications_moving_average_window(s)");
    if(config.getBooleanValue("Archiving"))
    {
        data_compressing();
    }
    open_csv_file();
    if(!config.getBooleanValue("Monitoring_only"))
    {
        if(!(config.getValue("Feedback_type")=="Metaphor" || config.getValue("Feedback_type")=="Injunctive"))
        {
            std::string chartType = config.getValue("Data_viz");
            if(chartType == "Line")
            {
                //qDebug() << "Creating LineChart factory ";
                factories["LineChart"] = std::make_unique<LineChartFactory>(config);
            }
            else if(chartType == "Bar")
            {
                //qDebug() << "Creating BarChart factory ";
                factories["BarChart"] = std::make_unique<BarChartFactory>(config);
            }
            else if(chartType == "Pie")
            {
                //qDebug() << "Creating PieChart factory ";
                factories["PieChart"] = std::make_unique<PieChartFactory>(config);
            }
            else
            {
                //qDebug() << "Error creating chart factory";
            }
        }
        qDebug()<<"Feedback started";
        lastNotification = QDateTime::currentDateTime();
        time_t currentTime = time(nullptr);
        std::string event = std::to_string(currentTime) + ";Feedback started\n";
        send_data_to_output("eventLog",event);
    }
    else
    {
        qDebug()<<"Monitoring only started";
        time_t currentTime = time(nullptr);
        std::string event = std::to_string(currentTime) + ";Monitoring only started\n";
        send_data_to_output("eventLog",event);
    }
    injunctive_slow=config.getDoubleValue("Injunctive_slow");
    injunctive_stop=config.getDoubleValue("Injunctive_stop");
    timeBetweenNotifications = ((config.getDoubleValue("Notifications_interval(min)"))*60.00);
    // Init for cpu usage formula
    init_cpu_getters();
    //Loading schaphandreDriver
    if (LoadScaphandreDriver(FALSE))
    {
        qDebug() << "Couldn't load Scaphandre Driver.";
    }
    //qDebug()<<"Test";
    double energy_consumption = ReadEnergyConsumption();
    if (energy_consumption < 0) {
        send_data_to_output("eventLog", std::to_string(time(nullptr)) + ";Energy driver unavailable\n");
    }
    if(!config.getBooleanValue("Monitoring_only") && (config.getValue("Feedback_type")!="Injunctive") && (config.getValue("Feedback_type")!="Metaphor"))
    {
        initializeCharts();
    }

    cpuMonitoringTimer->setInterval((config.getDoubleValue("Refresh_rate(s)")*1000));
    connect(cpuMonitoringTimer, &QTimer::timeout, this, &ChartFactoryManager::fetchData);
    cpuMonitoringTimer->start();

    activeWindowTimer->setInterval(1000);
    connect(activeWindowTimer, &QTimer::timeout, this, &ChartFactoryManager::activeWindow);
    activeWindowTimer->start();
}

ChartFactoryManager::~ChartFactoryManager() {
    close_csv_file();
    if(config.getBooleanValue("Archiving"))
    {
        data_compressing();
    }
    CloseScaphandre();
    cleanup_services();
}

ChartFactory* ChartFactoryManager::getChartFactory()
{
    std::string chartType = config.getValue("Data_viz");
    if(chartType == "Line")
    {
        return factories["LineChart"].get();
    }
    else if(chartType == "Bar")
    {
        return factories["BarChart"].get();
    }
    else if(chartType == "Pie")
    {
        return factories["PieChart"].get();
    }
    qDebug() << "Could not get chart.";
    return 0;   
}

void ChartFactoryManager::initializeCharts()
{
    // Get the list of process identifiers.
    DWORD all_processes_pids[1024], returned_processes_count;
    if (EnumProcesses(all_processes_pids, sizeof(all_processes_pids), &returned_processes_count)) {
        DWORD processes_count;
        // Calculate how many process identifiers were returned.
        processes_count = returned_processes_count / sizeof(DWORD);

        refresh_services();

        // Create a vector to store the keys
        std::vector<std::string> keys;

        // Iterate through the map and collect keys into the vector
        for (const auto& pair : activeProcess_Timestamp) {
            keys.push_back(pair.first);
        }

        for (unsigned int i = 0; i < processes_count; i++) {
            DWORD pid = all_processes_pids[i];

            HANDLE process_handle = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ,
                                                FALSE, pid);
            if (process_handle == nullptr) {
                continue;
            }
            string process_name = get_process_name(pid, process_handle);
            float process_cpu_usage = get_process_cpu_usage(pid, process_handle);
            if (!std::isfinite(process_cpu_usage) || process_cpu_usage < 0 || kInfinity <= process_cpu_usage) {
                process_cpu_usage = 0;
            }

            if (!is_process_service(pid) && process_name != "<unknown>") {
                record_measurements(
                    CPU_usage_map,
                    process_name,
                    process_name_count_map,
                    process_cpu_usage,
                    process_active,
                    keys);
            }
            else {
                record_measurements(
                    CPU_usage_map,
                    "<Unknown>",
                    process_name_count_map,
                    process_cpu_usage,
                    process_active,
                    keys);
            }
            CloseHandle(process_handle);
        }
    }
    else {
        qDebug("Can't enum processes !");
    }
    time_t currentTime = time(nullptr);
    for (const auto& pair : CPU_usage_map)
    {
        std::string process_name = pair.first;
        CPU_energy_map[process_name]=0;
    }
    UNIX_CPUEnergy_map[currentTime]=CPU_energy_map;
    updateCharts(UNIX_CPUEnergy_map);
    UNIX_CPUEnergy_map.clear();
    CPU_energy_map.clear();
}

void ChartFactoryManager::fetchData()
{
    time_t process_data_loop_start = time(nullptr);
    const tm* kLocalTime = localtime(&process_data_loop_start);
    int today = kLocalTime->tm_mday;
    if (current_day == -1) {
        current_day = today;
    }
    if (current_day != today) {
        close_csv_file();
        if(config.getBooleanValue("Archiving"))
        {
            data_compressing();
        }
        current_day = today;
        emit reloadRequested();
        //open_csv_file();
    }
    // Get the list of process identifiers.
    //qDebug() << "-------------------------------";
    DWORD all_processes_pids[1024], returned_processes_count;
    if (EnumProcesses(all_processes_pids, sizeof(all_processes_pids), &returned_processes_count)) {
        DWORD processes_count;
        // Calculate how many process identifiers were returned.
        processes_count = returned_processes_count / sizeof(DWORD);
        refresh_services();
        // Create a vector to store the keys
        std::vector<std::string> keys;
        // Iterate through the map and collect keys into the vector
        for (const auto& pair : activeProcess_Timestamp) {
            keys.push_back(pair.first);
        }
        for (unsigned int i = 0; i < processes_count; i++) {
            DWORD pid = all_processes_pids[i];

            HANDLE process_handle = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ,
                                                FALSE, pid);
            if (process_handle == nullptr) {
                continue;
            }

            string process_name = get_process_name(pid, process_handle);
            //qDebug() << "Attempting to recover CPU Usage of " << process_name;
            float process_cpu_usage = get_process_cpu_usage(pid, process_handle);
            //qDebug() << " CPU Usage  of  " << process_name << " : "<<process_cpu_usage;
            if (!std::isfinite(process_cpu_usage) || process_cpu_usage < 0 || kInfinity <= process_cpu_usage) {
                process_cpu_usage = 0;
            }
            if (!is_process_service(pid) && process_name != "<unknown>") {
                record_measurements(
                    CPU_usage_map,
                    process_name,
                    process_name_count_map,
                    process_cpu_usage,
                    process_active,
                    keys);
            }
            else {
                record_measurements(
                    CPU_usage_map,
                    "<Unknown>",
                    process_name_count_map,
                    process_cpu_usage,
                    process_active,
                    keys);
            }
            CloseHandle(process_handle);
        }
    }
    else {
        qDebug("Can't enum processes !");
    }
    time_t currentTime = time(nullptr);
    double energy_consumption = ReadEnergyConsumption();
    const bool energy_available = std::isfinite(energy_consumption) && energy_consumption >= 0;
    const double attributable_energy = energy_available ? energy_consumption : 0.0;
    if (!energy_available) {
        send_data_to_output("eventLog", std::to_string(currentTime) + ";Energy read failed\n");
    }
    UNIX_CPU_usage_map[currentTime]=CPU_usage_map;
    float totalCPU_Usage=0;
    double total_energy_consumption=0;
    for (const auto& pair : CPU_usage_map)
    {
        std::string process_name = pair.first;
        float process_cpu_usage = pair.second;
        if (!std::isfinite(process_cpu_usage) || process_cpu_usage < 0) {
            process_cpu_usage = 0;
        }
        bool is_active = false;
        if (process_active.find(process_name) != process_active.end()) {
            is_active = process_active[process_name];
        }
        float energy = static_cast<float>(process_cpu_usage * attributable_energy);
        if (!std::isfinite(energy) || energy < 0) {
            energy = 0;
        }
        totalCPU_Usage+=process_cpu_usage;
        total_energy_consumption+=energy;
        std::string data = std::to_string(currentTime) + ";"
                    + process_name + ";"
                    + std::to_string(process_cpu_usage) + ";"
                    + std::to_string(energy) + ";"
                    + std::to_string(is_active)
                    + "\n";
        send_data_to_output("energyLog",data);
        //qDebug() << process_name << " : " << process_cpu_usage << "%  of " << energy_consumption << "mWh which is "<<energy<<"mWh.";
        CPU_energy_map[process_name]=energy;
    }
    //Save total
    std::string data = std::to_string(currentTime) + ";"
                       + "TOTAL ENERGY" + ";"
                       + std::to_string(totalCPU_Usage) + ";"
                       + (energy_available ? std::to_string(energy_consumption) : std::string("NaN")) + ";"
                       + "NaN"
                       + "\n";
    send_data_to_output("energyLog",data);

    UNIX_CPUEnergy_map[currentTime]=CPU_energy_map;
    //UpdateCharts
    if(!config.getBooleanValue("Monitoring_only") && (config.getValue("Feedback_type")!="Injunctive" && config.getValue("Feedback_type")!="Metaphor"))
    {
        //qDebug() << "Updating charts";
        updateCharts(UNIX_CPUEnergy_map);
    }
    else if(config.getValue("Feedback_type")=="Injunctive")
    {
        const float totalCpuPercent = totalCPU_Usage * 100.0f;
        if(totalCpuPercent<injunctive_slow)
        {
            emit cpuUsageStateChanged(0);
        }
        else if (totalCpuPercent<injunctive_stop)
        {
            emit cpuUsageStateChanged(1);
        }
        else
        {
            emit cpuUsageStateChanged(2);
        }
    }
    else if(config.getValue("Feedback_type")=="Metaphor")
    {
        emit metaphorUpdate(total_energy_consumption);
    }
    if(config.getBooleanValue("Notifications_on") && !config.getBooleanValue("Monitoring_only"))
    {
        updateHistoricalDataBuffer(UNIX_CPU_usage_map);
        send_notifications(UNIX_CPU_usage_map,totalCPU_Usage);
    }

    UNIX_CPU_usage_map.clear();
    CPU_usage_map.clear();
    UNIX_CPUEnergy_map.clear();
    CPU_energy_map.clear();
    process_name_count_map.clear();
}

void ChartFactoryManager::activeWindow()
{
    char wnd_title[MAX_PATH] = {0};
    HWND activeWindow = GetForegroundWindow();
    if (activeWindow != NULL) {
        GetWindowTextA(activeWindow, wnd_title, MAX_PATH);
        DWORD processId;
        GetWindowThreadProcessId(activeWindow, &processId);

        HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processId);
        if (hProcess != NULL) {
            TCHAR processPath[MAX_PATH];
            DWORD pathSize = MAX_PATH;
            if (QueryFullProcessImageName(hProcess, 0, processPath, &pathSize) != 0) {
                std::wstring processPathStr(processPath);
                std::wstring exeName = std::filesystem::path(processPathStr).filename().wstring();

                // Convert the wide string to narrow string for exeName
                int exeNameLength = WideCharToMultiByte(CP_UTF8, 0, exeName.c_str(), -1, nullptr, 0, nullptr, nullptr);
                if (exeNameLength <= 1) {
                    CloseHandle(hProcess);
                    return;
                }
                std::string narrowExeName(exeNameLength, '\0');
                WideCharToMultiByte(CP_UTF8, 0, exeName.c_str(), -1, &narrowExeName[0], exeNameLength, nullptr, nullptr);
                narrowExeName.resize(exeNameLength - 1);

                // Convert processPath to narrow string
                int pathLength = WideCharToMultiByte(CP_UTF8, 0, processPath, -1, nullptr, 0, nullptr, nullptr);
                if (pathLength <= 1) {
                    CloseHandle(hProcess);
                    return;
                }
                std::string narrowProcessPath(pathLength, '\0');
                WideCharToMultiByte(CP_UTF8, 0, processPath, -1, &narrowProcessPath[0], pathLength, nullptr, nullptr);
                narrowProcessPath.resize(pathLength - 1);

                std::time_t currentTime = std::time(nullptr);

                activeProcess_Timestamp.push_back({narrowExeName, currentTime});
                while (!activeProcess_Timestamp.empty() &&
                       currentTime - activeProcess_Timestamp.front().second > 60) {
                    activeProcess_Timestamp.erase(activeProcess_Timestamp.begin());
                }
                std::string activity = std::to_string(currentTime) + ";" + narrowExeName + ";" + narrowProcessPath + ";" + wnd_title + "\n";
                //qDebug()<< activity;
                send_data_to_output("activityLog",activity);
            }
            else
            {
                qDebug()<< "Unable to retrieve process path.";
            }
            CloseHandle(hProcess);
        }
        else {
            qDebug()<< "Failed to open process.";
        }
    }
    else
    {
        qDebug()<< "Active Window NULL";
    }
}

void ChartFactoryManager::updateCharts(std::unordered_map<int, std::unordered_map<std::string, float>> UNIX_CPU_usage_map)
{
    for (auto& pair : factories) {
        pair.second->updateData(UNIX_CPU_usage_map);
    }
}

void ChartFactoryManager::record_measurements(
    std::unordered_map<std::string, float>& cpu_usage_map,
    const std::string& name,
    std::unordered_map<std::string, int>& process_name_count_map,
    const float process_cpu_usage,
        std::unordered_map<std::string, bool>& process_active,
    std::vector<std::string> activeProcess
    )
{
    auto cpu_it = cpu_usage_map.find(name);
    if (cpu_it == cpu_usage_map.end()) {
        cpu_usage_map[name] = 0;
        process_name_count_map[name] = 0;
        process_active[name] = false;
    }

    const float sanitized_cpu_usage = std::isfinite(process_cpu_usage) && process_cpu_usage > 0 ? process_cpu_usage : 0;
    cpu_usage_map[name] += sanitized_cpu_usage;
    process_name_count_map[name] += 1;

    // Check if the name is in the activeProcess vector
    if (std::find(activeProcess.begin(), activeProcess.end(), name) != activeProcess.end()) {
        process_active[name] = true;
    }
}

std::string ChartFactoryManager::highestConsuming(std::deque<std::unordered_map<int, std::unordered_map<std::string, float>>> historicalDataBuffer) {
    if (historicalDataBuffer.empty())
    {
        return "";
    }
    std::unordered_map<std::string, float> totalCPUUsage;
    for (const auto& cpuDataMap : historicalDataBuffer) {
        for (const auto& entry : cpuDataMap) {
            for (const auto& cpuUsageEntry : entry.second) {
                // Extract process name and consumption
                std::string processName = cpuUsageEntry.first;
                float consumption = cpuUsageEntry.second;

                // Accumulate CPU usage for each process
                totalCPUUsage[processName] += consumption;
            }
        }
    }
    float maxCPUUsage = 0.0;
    std::string highestConsumingProcess = "";
    for (const auto& entry : totalCPUUsage) {
        if (entry.second > maxCPUUsage) {
            maxCPUUsage = entry.second;
            highestConsumingProcess = entry.first;
        }
    }
    return highestConsumingProcess;
}
void ChartFactoryManager::updateHistoricalDataBuffer(const std::unordered_map<int, std::unordered_map<std::string, float>>& data) {
    historicalDataBuffer.push_back(data);
    while (historicalDataBuffer.size() > floating_average_window)
    {
        historicalDataBuffer.pop_front();
    }
}
float ChartFactoryManager::calculateMovingAverage(std::deque<std::unordered_map<int, std::unordered_map<std::string, float>>> historicalDataBuffer) {
    float totalCPUUsage = 0.0;
    float totalDataPoints = 0;

    for (const auto& cpuDataMap : historicalDataBuffer)
    {
        for (const auto& entry : cpuDataMap)
        {
            for (const auto& cpuUsageEntry : entry.second)
            {
                totalCPUUsage += cpuUsageEntry.second;
            }
            totalDataPoints++;
        }
    }
    // Calculate the moving average
    if (totalDataPoints > 0)
    {
        return totalCPUUsage / totalDataPoints;
    } else
    {
        return 0.0;
    }
}
void ChartFactoryManager::send_notifications(std::unordered_map<int, std::unordered_map<std::string, float>> /*UNIX_CPU_usage_map*/,float totalCPU_Usage)
{
    QDateTime minTimeNextNotification = lastNotification.addSecs(timeBetweenNotifications);
    QDateTime currentTime = QDateTime::currentDateTime();
    if(minTimeNextNotification < currentTime)
    {
        if(config.getValue("CPU_Analysis")=="MovingAVG")
        {
            if(movingAverage==-1)
            {
                movingAverage = calculateMovingAverage(historicalDataBuffer);
                qDebug() << "Initializing moving average at : "<<movingAverage<<" %";
            }
            float newMovingAverage = calculateMovingAverage(historicalDataBuffer);
            qDebug() << "Comparing previous moving average at : "<<movingAverage<<" %" << " to "<< newMovingAverage << "%";
            if(newMovingAverage>movingAverage*(1+(config.getDoubleValue("Surge_interval(%)")/100.00)))
            {
                int increase = movingAverage > 0 ? ((newMovingAverage / movingAverage)*100)-100 : 100;
                if(config.getValue("Notifications_type")=="Surge")
                {
                    qDebug() << "CPU % Usage increase of " + QString::number(increase) + "%";
                    QString message = "CPU % Usage increase of " + QString::number(increase) + "%";
                    if (nm->showNotification("Surge warning",message,"surge")) {
                        lastNotification=currentTime;
                    }
                }
                else if(config.getValue("Notifications_type")=="Surge_app")
                {
                    QString appName = QString::fromStdString(highestConsuming(historicalDataBuffer));
                    qDebug() << "CPU % Usage increase of " + QString::number(increase) + "% -" + appName;
                    QString message = "CPU % Usage increase of " + QString::number(increase) + "% -" + appName;
                    if (nm->showNotification("Surge warning",message,"surge")) {
                        lastNotification=currentTime;
                    }
                }
                else if(config.getValue("Notifications_type")=="Surge_lumos")
                {
                    if (nm->showNotification("Surge warning","Empty","surge_lumos")) {
                        lastNotification=currentTime;
                    }
                }
                else if(config.getValue("Notifications_type")=="Audio")
                {
                    if (nm->showNotification("Surge warning","Empty","audio")) {
                        lastNotification=currentTime;
                    }
                }
            }
            movingAverage = newMovingAverage;
        }
        else if(config.getValue("CPU_Analysis")=="Plateaux")
        {
            if(historicalDataBuffer.size() >= floating_average_window)
            {
                float totalCPUUsage = 0.0;
                float totalDataPoints = 0;

                for (const auto& cpuDataMap : historicalDataBuffer)
                {
                    for (const auto& entry : cpuDataMap)
                    {
                        for (const auto& cpuUsageEntry : entry.second)
                        {
                            totalCPUUsage += cpuUsageEntry.second;
                        }
                        totalDataPoints++;
                    }
                }
                // Calculate the newPlateau
                float newPlateau;
                if (totalDataPoints > 0)
                {
                    newPlateau = totalCPUUsage / totalDataPoints;
                }
                else
                {
                    newPlateau = 0.00;
                }

                if(newPlateau > plateau)
                {
                    if(plateau != -1)
                    {
                        int increase = ((newPlateau / plateau)*100)-100;
                        if(config.getValue("Notifications_type")=="Surge")
                        {
                            qDebug() << "CPU % Usage increase of " + QString::number(increase) + "%";
                            QString message = "CPU % Usage increase of " + QString::number(increase) + "%";
                            if (nm->showNotification("Surge warning",message,"surge")) {
                                lastNotification=currentTime;
                            }
                        }
                        else if(config.getValue("Notifications_type")=="Surge_app")
                        {
                            QString appName = QString::fromStdString(highestConsuming(historicalDataBuffer));
                            qDebug() << "CPU % Usage increase of " + QString::number(increase) + "% -" + appName;
                            QString message = "CPU % Usage increase of " + QString::number(increase) + "% -" + appName;
                            if (nm->showNotification("Surge warning",message,"surge")) {
                                lastNotification=currentTime;
                            }
                        }
                        else if(config.getValue("Notifications_type")=="Surge_lumos")
                        {
                            if (nm->showNotification("Surge warning","Empty","surge_lumos")) {
                                lastNotification=currentTime;
                            }
                        }
                        else if(config.getValue("Notifications_type")=="Audio")
                        {
                            if (nm->showNotification("Surge warning","Empty","audio")) {
                                lastNotification=currentTime;
                            }
                        }
                    }
                    plateau = newPlateau;
                }
            }


        }
        else if(config.getValue("CPU_Analysis")=="Quarter")
        {
            const float totalCpuPercent = totalCPU_Usage * 100.0f;
            if(totalCpuPercent>75.0 && interval<75.00)
            {
                interval=75.00;
                QString message = "Heavy CPU Usage";
                if (nm->showNotification("CPU Usage Warning",message,"surge")) {
                    lastNotification=currentTime;
                }

            }
            else if (totalCpuPercent>50.0 && interval<50.00)
            {
                interval=50.00;
                QString message = "Moderate CPU Usage";
                if (nm->showNotification("CPU Usage Warning",message,"surge")) {
                    lastNotification=currentTime;
                }
            }
            else if (totalCpuPercent>25.0 && interval<25.00)
            {
                interval=25.00;
                QString message = "Light CPU Usage";
                if (nm->showNotification("CPU Usage Warning",message,"surge")) {
                    lastNotification=currentTime;
                }
            }

            if(interval>=75.00)
            {
                interval=75.00;
            }
            else if(interval>=50.00)
            {
                interval=50.00;
            }
            else if(interval>=25.00)
            {
                interval=25.00;
            }
            else
            {
                interval=0.00;
            }
        }
    }
}
