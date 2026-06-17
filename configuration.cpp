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

#include "configuration.h"
#include "applicationpaths.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cctype>
#include <stdexcept>
#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>

namespace {
std::string trimmedStdString(const std::string& value)
{
    return QString::fromStdString(value).trimmed().toStdString();
}
}

Configuration::Configuration(const std::string& filename) : filename_(filename)
{
    try {
        std::ifstream configFile(filename_);
        if (!configFile.is_open()) {
            throw std::runtime_error("Unable to open file: " + filename_);
        }
        qDebug() << "Opening file: " << filename_;
        std::string line;
        while (std::getline(configFile, line)) {
            if (!line.empty() && line[0] != '#') { // Skip comments and empty lines
                std::istringstream iss(line);
                std::string key, value;
                if (std::getline(iss, key, '=') && std::getline(iss, value)) {
                    configValues_[trimmedStdString(key)] = trimmedStdString(value);
                    qDebug() << key << " : " << value;
                }
            }
        }
        configFile.close();
    } catch (const std::exception& ex) {
        std::cerr << "Exception in parseConfigFile(): " << ex.what() << std::endl;
    }
}

Configuration::Configuration() {
    QDir configDir(ApplicationPaths::configsDir());
    bool loadedConfig = false;

    const QString masterConfigPath = configDir.filePath("config_master");
    if (QFileInfo::exists(masterConfigPath)) {
        loadConfigFile(masterConfigPath);
        qDebug("Found master config, loading it.");
        loadedConfig = true;
    }

    QString grpValue;
    QFile grpFile(configDir.filePath("grp.txt"));
    if (grpFile.exists() && grpFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&grpFile);
        grpValue = in.readLine().trimmed();
        grpFile.close();
    }

    QStringList configFiles = configDir.entryList(QStringList() << "config-*-*", QDir::Files);
    configFiles.sort();

    for (const QString& configFileName : configFiles) {
        if (loadedConfig) {
            break;
        }

        const QStringList parts = configFileName.split("-");
        if (parts.size() < 3) {
            qDebug() << "Invalid config file name:" << configFileName;
            continue;
        }

        const QDate startDate = QDate::fromString(parts[1], "dd_MM_yyyy");
        const QDate endDate = QDate::fromString(parts[2], "dd_MM_yyyy");
        if (!startDate.isValid() || !endDate.isValid()) {
            qDebug() << "Invalid date range in config file name:" << configFileName;
            continue;
        }

        const QString fileGroup = parts.size() > 3 ? parts[3] : QString();
        const bool groupMatches = grpValue.isEmpty() || fileGroup == grpValue;
        const QDate currentDate = QDate::currentDate();
        if (groupMatches && currentDate >= startDate && currentDate <= endDate) {
            loadConfigFile(configDir.filePath(configFileName));
            qDebug() << "Found timed config, loading it:" << configFileName;
            loadedConfig = true;
            break;
        }
    }

    if (!loadedConfig) {
        QString filePath = configDir.filePath("config_BU");
        loadConfigFile(filePath);
        qDebug("Found back up config, loading it.");
    }
}

void Configuration::loadConfigFile(const QString& filePath) {
    try {
        std::ifstream configFile(filePath.toStdString());
        if (!configFile.is_open()) {
            throw std::runtime_error("Unable to open file: " + filePath.toStdString());
        }
        qDebug() << "Loading config file:" << filePath;
        std::string line;
        while (std::getline(configFile, line)) {
            if (!line.empty() && line[0] != '#') { // Skip comments and empty lines
                std::istringstream iss(line);
                std::string key, value;
                if (std::getline(iss, key, '=') && std::getline(iss, value)) {
                    configValues_[trimmedStdString(key)] = trimmedStdString(value);
                    //qDebug() << key.c_str() << " : " << value.c_str();
                }
            }
        }
        configFile.close();
    } catch (const std::exception& ex) {
        std::cerr << "Exception in loadConfigFile(): " << ex.what() << std::endl;
    }
}

std::string Configuration::getValue(const std::string& key) const {
    try {
        auto it = configValues_.find(key);
        if (it != configValues_.end()) {
            //qDebug() << "returning value for key " << key << " : " << it->second;
            return it->second;
        } else {
            throw std::out_of_range("Key not found: " + key);
        }
    } catch (const std::exception& ex) {
        std::cerr << "Exception in getValue(): " << ex.what() << std::endl;
        return "";
    }
}

double Configuration::getDoubleValue(const std::string& key) const {
    try {
        auto it = configValues_.find(key);
        if (it != configValues_.end()) {
            //qDebug() << "returning value for key " << key << " : " << it->second;
            QString valueQString = QString::fromStdString(it->second);
            return valueQString.toDouble();
        } else {
            throw std::out_of_range("Key not found: " + key);
        }
    } catch (const std::exception& ex) {
        std::cerr << "Exception in getValue(): " << ex.what() << std::endl;
        return -1;
    }
}

bool Configuration::getBooleanValue(const std::string& key) const {
    try {
        auto it = configValues_.find(key);
        if (it != configValues_.end()) {
            std::string value = it->second;

            // Convert string to lowercase
            for (char& c : value) {
                c = std::tolower(static_cast<unsigned char>(c));
            }
            if (value == "true" || value == "1") {
                return true;
            } else if (value == "false" || value == "0") {
                return false;
            } else {
                throw std::invalid_argument("Invalid boolean value: " + value);
            }
        } else {
            throw std::out_of_range("Key not found: " + key);
        }
    } catch (const std::exception& ex) {
        std::cerr << "Exception in getBooleanValue(): " << ex.what() << std::endl;
        return false; // Default return if key not found or invalid value
    }
}
