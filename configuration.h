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

#ifndef CONFIGURATION_H
#define CONFIGURATION_H

#include <map>
#include <string>
#include <QDir>
#include <QDebug>
#include <QDateTime>

class Configuration {
public:
    Configuration();
    Configuration(const std::string& filename);
    std::string getValue(const std::string& key) const;
    double getDoubleValue(const std::string& key) const;
    bool getBooleanValue(const std::string& key) const;

private:
    std::string filename_;
    std::map<std::string, std::string> configValues_;
    void loadConfigFile(const QString& filePath);
};

#endif // CONFIGURATION_H
