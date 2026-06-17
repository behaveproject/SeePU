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

#pragma once
#include <windows.h>
#include <psapi.h>
#include <string>
#include <iostream>

using namespace std;

bool is_process_service(DWORD);

string get_process_name(DWORD, HANDLE);

void refresh_services();
void cleanup_services();
