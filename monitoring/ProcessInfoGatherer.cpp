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

#include "ProcessInfoGatherer.h"


static SC_HANDLE sc_handle = nullptr;
static BYTE* services = nullptr;
static DWORD services_length = 0;

/*
* This method exists because the call to EnumServicesStatusExA is slow for some reason.
* 
* This method refreshes the list of service processes and stores in the services
*/
void refresh_services() {
	if (services != nullptr) {
		free(services);
        services = nullptr;
	}
    services_length = 0;

    if (sc_handle == nullptr) {
        sc_handle = OpenSCManagerA(nullptr, nullptr, SC_MANAGER_ENUMERATE_SERVICE);
        if (sc_handle == nullptr) {
            return;
        }
    }

	DWORD pcb_bytes_needed = 0;
	DWORD lp_resume_handle = 0;
	constexpr DWORD service_type = (SERVICE_DRIVER | SERVICE_FILE_SYSTEM_DRIVER | SERVICE_KERNEL_DRIVER
		| SERVICE_WIN32 | SERVICE_WIN32_OWN_PROCESS | SERVICE_WIN32_SHARE_PROCESS);

	EnumServicesStatusExA(
		sc_handle,
		SC_ENUM_PROCESS_INFO,
		service_type,
		SERVICE_STATE_ALL,
		nullptr,
		0,
		&pcb_bytes_needed,
		&services_length,
		&lp_resume_handle,
        nullptr);

    if (pcb_bytes_needed == 0) {
        return;
    }

	lp_resume_handle = 0;
	services = static_cast<BYTE*>(malloc(sizeof(BYTE) * pcb_bytes_needed));
    if (services == nullptr) {
        return;
    }
	const DWORD cb_buff_size = pcb_bytes_needed;

	if (!EnumServicesStatusExA(
		sc_handle,
		SC_ENUM_PROCESS_INFO,
		service_type,
		SERVICE_STATE_ALL,
		services,
		cb_buff_size,
		&pcb_bytes_needed,
		&services_length,
		&lp_resume_handle,
		nullptr
	)) {
        free(services);
        services = nullptr;
        services_length = 0;
    }
}


void cleanup_services() {
    if (services != nullptr) {
        free(services);
        services = nullptr;
    }
    services_length = 0;
    if (sc_handle != nullptr) {
        CloseServiceHandle(sc_handle);
        sc_handle = nullptr;
    }
}


bool is_process_service(const DWORD pid) {
    if (services == nullptr) {
        return false;
    }
	for (DWORD i = 0; i < services_length; i++) {
		const ENUM_SERVICE_STATUS_PROCESSA* service_status =
			reinterpret_cast<ENUM_SERVICE_STATUS_PROCESSA*>((services + (i * sizeof(ENUM_SERVICE_STATUS_PROCESSA))));
		if (service_status->ServiceStatusProcess.dwProcessId == pid) {
			return true;
		}
	}
	return false;
}

string get_process_name(DWORD pid, const HANDLE process_handle) {
    (void)pid;
	TCHAR sz_process_name[MAX_PATH] = TEXT("<unknown>");

	// Get the process name.

	if (nullptr != process_handle) {
		HMODULE h_module;
		DWORD cb_needed;

		if (EnumProcessModulesEx(process_handle, &h_module, sizeof(h_module),
			&cb_needed, LIST_MODULES_ALL)) {
			GetModuleBaseName(process_handle, nullptr, sz_process_name,
				sizeof(sz_process_name) / sizeof(TCHAR));
		}
	}

	auto ws = std::wstring(sz_process_name);
	auto str = std::string(ws.begin(), ws.end());

	return str;
}
