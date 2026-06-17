/*
 * Copyright (c) 2024-2026, Thomas Zaragoza, Université de Pau et des Pays de l'Adour.
 * All rights reserved. This program and the accompanying materials
 * are made available under the terms of the
 * GNU General Public License v3.0 only (GPL-3.0-only)
 * which accompanies this distribution, and is available at
 * https://www.gnu.org/licenses/gpl-3.0.en.html
 *
 * Author : Thomas Zaragoza
 * Contributor : Lylian Siffre
 */

#include <QStandardPaths>
#include <QDir>
#include <QString>
#include <QDebug>
#include <windows.h>
#include <psapi.h>
#include <map>
#include <mutex>
#include <string>

//Methods
std::string get_system_username();
void init_cpu_getters();
void update_user_time(DWORD, ULARGE_INTEGER);
void update_time(DWORD, ULARGE_INTEGER);
void update_sys_time(DWORD, ULARGE_INTEGER);
ULARGE_INTEGER get_user_time(DWORD);
ULARGE_INTEGER get_time(DWORD);
ULARGE_INTEGER get_sys_time(DWORD);
float get_process_cpu_usage(DWORD, HANDLE);
float get_process_cpu_usage();
