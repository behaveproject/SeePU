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
#ifndef DATALOGGER_H
#define DATALOGGER_H

#include "monitoring/SystemInfoGatherer.h"
#include "time.h"
#include <string>
#include <fstream>
#include "configuration.h"
#include <QDir>
#include <QProcess>
#include <Windows.h>


extern std::ofstream printfile;
extern std::ofstream activityLog;
extern std::ofstream eventLog;

void open_csv_file();
void close_csv_file();
void data_compressing();
void send_data_to_output(std::string fileName , const std::string& data);



#endif // DATALOGGER_H
