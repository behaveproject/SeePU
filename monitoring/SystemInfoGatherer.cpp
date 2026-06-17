/*
 * Copyright (c) 2024-2026, Thomas Zaragoza, Université de Pau et des Pays de l'Adour.
 * All rights reserved. This program and the accompanying materials
 * are made available under the terms of the
 * GNU General Public License v3.0 only (GPL-3.0-only)
 * which accompanies this distribution, and is available at
 * https://www.gnu.org/licenses/gpl-3.0.en.html
 *
 * Author : Thomas Zaragoza
 * Contributor : Lylian Siffre ( lylian.siffre@impakt.io )
 */

#include "SystemInfoGatherer.h"

static int number_of_processors;
static std::map<DWORD, ULARGE_INTEGER> process_user_time_map;
static std::map<DWORD, ULARGE_INTEGER> process_sys_time_map;
static std::map<DWORD, ULARGE_INTEGER> process_time_map;

std::string get_system_username() {
    return QDir::home().dirName().toStdString();
}

void init_cpu_getters() {
    SYSTEM_INFO sys_info;

    GetSystemInfo(&sys_info);
    number_of_processors = sys_info.dwNumberOfProcessors;
}

void update_user_time(const DWORD pid, const ULARGE_INTEGER time) {
    process_user_time_map[pid] = time;
}

void update_time(const DWORD pid, const ULARGE_INTEGER time) {
    process_time_map[pid] = time;
}

void update_sys_time(const DWORD pid, const ULARGE_INTEGER time) {
    process_sys_time_map[pid] = time;
}

ULARGE_INTEGER get_user_time(const DWORD pid) {
    auto it = process_user_time_map.find(pid);
    if (it != process_user_time_map.end()) {
        return it->second;
    }
    else {
        //qDebug("Error getting user_time, returning now.");
        FILETIME ftime;
        GetSystemTimeAsFileTime(&ftime);
        ULARGE_INTEGER now;
        memcpy(&now, &ftime, sizeof(FILETIME));
        return now;
    }
}

ULARGE_INTEGER get_time(const DWORD pid) {
    auto it = process_time_map.find(pid);
    if (it != process_time_map.end()) {
        return it->second;
    }
    else {
        //qDebug("Error getting time, returning now.");
        FILETIME ftime;
        GetSystemTimeAsFileTime(&ftime);
        ULARGE_INTEGER now;
        memcpy(&now, &ftime, sizeof(FILETIME));
        return now;
    }
}

ULARGE_INTEGER get_sys_time(const DWORD pid) {
    auto it = process_sys_time_map.find(pid);
    if (it != process_sys_time_map.end()) {
        return it->second;
    }
    else {
        //qDebug("Error getting system_time, returning now.");
        FILETIME ftime;
        GetSystemTimeAsFileTime(&ftime);
        ULARGE_INTEGER now;
        memcpy(&now, &ftime, sizeof(FILETIME));
        return now;
    }
}

/*
 * This method returns the percentage of CPU used by the process corresponding to the passed pid &
 * handle.
 *
 * This is non trivial, "usage" of CPU is computed from the time the process occupied the cpu over a
 * period of time.
 * There are a total of 3 different times:
 *  - Total elapsed time since last call.
 *  - User time "used" since last call.
 *  - Kernel (sys) time "used" since last call.
 *
 * The formula is simple:
 * CPU% = (user_time + kernel_time) / total_time
 *
 * /!\ It is important to divide the result by the number of processors to get an accurate
 * percentage, otherwise, your percentage can be above 100%.
 */
float get_process_cpu_usage(const DWORD pid, const HANDLE process_handle) {

    FILETIME ftime, fsys, fuser;
    ZeroMemory(&ftime, sizeof(FILETIME));
    ZeroMemory(&fsys, sizeof(FILETIME));
    ZeroMemory(&fuser, sizeof(FILETIME));

    ULARGE_INTEGER now, sys, user, last_sys_cpu, last_user_cpu, last_cpu;
    ZeroMemory(&now, sizeof(ULARGE_INTEGER));
    ZeroMemory(&sys, sizeof(ULARGE_INTEGER));
    ZeroMemory(&user, sizeof(ULARGE_INTEGER));
    ZeroMemory(&last_sys_cpu, sizeof(ULARGE_INTEGER));
    ZeroMemory(&last_user_cpu, sizeof(ULARGE_INTEGER));
    ZeroMemory(&last_cpu, sizeof(ULARGE_INTEGER));

    float percent;

    GetSystemTimeAsFileTime(&ftime);
    memcpy(&now, &ftime, sizeof(FILETIME));

    if (process_handle == nullptr ||
        !GetProcessTimes(process_handle, &ftime, &ftime, &fsys, &fuser)) {
        update_time(pid, now);
        return 0.0f;
    }

    memcpy(&sys, &fsys, sizeof(FILETIME));
    memcpy(&user, &fuser, sizeof(FILETIME));

    last_sys_cpu = get_sys_time(pid);
    last_user_cpu = get_user_time(pid);
    last_cpu = get_time(pid);

    // Debugging the values of sys, user, last_sys_cpu, and last_user_cpu
    /*
    qDebug() << "sys: " << sys.QuadPart;
    qDebug() << "user: " << user.QuadPart;
    qDebug() << "last_sys_cpu: " << last_sys_cpu.QuadPart;
    qDebug() << "last_user_cpu: " << last_user_cpu.QuadPart;
    */

    // PID re-attribution guard
    if ((sys.QuadPart < last_sys_cpu.QuadPart)
        || (user.QuadPart < last_user_cpu.QuadPart)) {
        //qDebug() << "PID re-attributtion guard";
        percent = 0;
    }
    else {
        percent = static_cast<float>((sys.QuadPart - last_sys_cpu.QuadPart) + (user.QuadPart - last_user_cpu.QuadPart));
        const ULONGLONG elapsed = now.QuadPart - last_cpu.QuadPart;
        if (elapsed == 0 || number_of_processors <= 0) {
            percent = 0;
        }
        else {
            percent /= static_cast<float>(elapsed);
            percent /= static_cast<float>(number_of_processors);
        }
    }

    update_sys_time(pid, sys);
    update_user_time(pid, user);
    update_time(pid, now);

    return percent;
}

float get_process_cpu_usage() {
    return get_process_cpu_usage(-1, nullptr);
}
