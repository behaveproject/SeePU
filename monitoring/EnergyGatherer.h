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

#include <Windows.h>
#include <QDebug>


// Intel MSRs
constexpr UINT64 MSR_RAPL_POWER_UNIT = 0x606;
constexpr UINT64 MSR_PKG_ENERGY_STATUS = 0x611;
constexpr UINT64 MSR_DRAM_ENERGY_STATUS = 0x00000619;
constexpr UINT64 MSR_PP0_ENERGY_STATUS = 0x00000639;
constexpr UINT64 MSR_PP1_ENERGY_STATUS = 0x00000641;
constexpr UINT64 MSR_PLATFORM_ENERGY_STATUS = 0x0000064d;

int LoadScaphandreDriver(BOOL = false);

float ReadEnergyConsumption(UINT64, BOOL = true);

float ReadEnergyConsumption(BOOL = true);

void CloseScaphandre();
