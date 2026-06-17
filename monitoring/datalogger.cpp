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

#include "datalogger.h"
#include "applicationpaths.h"

#include <QCoreApplication>
#include <QDebug>
#include <QFileInfo>
#include <QStandardPaths>

std::ofstream printfile;
std::ofstream activityLog;
std::ofstream eventLog;

void open_csv_file()
{
    //qDebug("Opening new CSV files");
    const std::string username = get_system_username();
    const time_t now = time(nullptr);
    const tm* ptm = localtime(&now);
    char buffer[32];
    // Format: 15_06_2009
    strftime(buffer, 32, "%d_%m_%Y", ptm);
    //strftime(buffer, 32, "%d_%m_%Y_%H_%M_%S", ptm);
    // Create a 'data' folder if it doesn't exist
    QString dataFolderPath = ApplicationPaths::dataDir();
    QDir().mkpath(dataFolderPath);

    const std::string file_name = dataFolderPath.toStdString() + "/log-" + std::string(buffer) + "-" + username + ".csv";
    const std::string file_name2 = dataFolderPath.toStdString() + "/Activity_log-" + std::string(buffer) + "-" + username + ".csv";
    const std::string file_name3 = dataFolderPath.toStdString() + "/Event_log-" + std::string(buffer) + "-" + username + ".csv";

    const std::ifstream f(file_name);
    const std::ifstream f2(file_name2);
    const std::ifstream f3(file_name3);

    const bool exists = f.good();
    const bool exists2 = f2.good();
    const bool exists3 = f3.good();

    printfile.open(file_name, std::ofstream::out | std::ofstream::app);
    activityLog.open(file_name2, std::ofstream::out | std::ofstream::app);
    eventLog.open(file_name3, std::ofstream::out | std::ofstream::app);

    if (!printfile.is_open()) {
        qDebug() << "Failed to open energy log:" << QString::fromStdString(file_name);
    }
    if (!activityLog.is_open()) {
        qDebug() << "Failed to open activity log:" << QString::fromStdString(file_name2);
    }
    if (!eventLog.is_open()) {
        qDebug() << "Failed to open event log:" << QString::fromStdString(file_name3);
    }

    if (exists)
    {
        //File already exists
    }
    else
    {
        send_data_to_output("energyLog","TIME;NAME;CPU;CPUC;ActiveWindow\n");
    }
    if (exists2)
    {
        //File already exists

    }
    else
    {
        send_data_to_output("activityLog","TIME;Executable_Name;Executable_Path;Active_Window\n");
    }
    if (exists3)
    {
        //File already exists

    }
    else
    {
        send_data_to_output("eventLog","TIME;EVENT\n");
    }
}

void close_csv_file()
{
    printfile.close();
    activityLog.close();
    eventLog.close();
}

void send_data_to_output(std::string file, const std::string& data)
{
    if(file=="energyLog")
    {
        if (printfile.is_open()) {
            printfile << data;
        }
    }
    else if(file=="activityLog")
    {
        if (activityLog.is_open()) {
            activityLog << data;
        }
    }
    else if(file=="eventLog")
    {
        if (eventLog.is_open()) {
            eventLog << data;
        }
    }
    else
    {
        qDebug() << "Error when sending data to output, incorrect filename parameter";
    }
}

void data_compressing()
{
    //qDebug() << "Compressing old data";
    QDateTime currentDate = QDateTime::currentDateTime();
    QString dataFolderPath = ApplicationPaths::dataDir();
    QDir directory(dataFolderPath);
    QStringList csvFileList = directory.entryList(QStringList() << "*.csv", QDir::Files);
    // Iterate through the list of CSV files
    for (const QString &csvFileName : csvFileList) {
        // Get the file's information
        QFileInfo fileInfo(directory.filePath(csvFileName));
        QString name = fileInfo.baseName();
        QStringList parts = name.split("-");
        if (parts.size() < 2) {
            qDebug() << "Invalid file name format:" << csvFileName;
            continue;
        }
        QString datePart = parts[1];
        QDateTime fileDate = QDateTime::fromString(datePart, "dd_MM_yyyy");
        if (fileDate.date() == currentDate.date()) {
            continue; // File is named after the current day, skip it
        }
        QString archiveFolderPath = dataFolderPath + "/archive";
        if (!QDir(archiveFolderPath).exists()) {
            QDir().mkdir(archiveFolderPath);
        }
        QString csvFileNameWithoutExtension = name.split(".")[0];
        QString archiveFilePath = archiveFolderPath + "/" + csvFileNameWithoutExtension + ".tar.gz";
        QStringList arguments;
        arguments << "czf" << archiveFilePath << fileInfo.filePath();
        //qDebug()<<arguments;
        QProcess compressionProcess;
        compressionProcess.start("tar.exe", arguments);
        if (!compressionProcess.waitForStarted()) {
            qDebug() << "Unable to start tar.exe for data archiving.";
            continue;
        }
        compressionProcess.waitForFinished(-1); // Wait for the compression process to finish

        if (compressionProcess.exitStatus() == QProcess::NormalExit && compressionProcess.exitCode() == 0)
        {
            QFile::remove(fileInfo.filePath());
        }
        else {
            qDebug() << "Data archiving failed for" << fileInfo.filePath()
                     << compressionProcess.errorString()
                     << compressionProcess.readAllStandardError();
        }
    }
    //qDebug()<< "Done compressing";
}
