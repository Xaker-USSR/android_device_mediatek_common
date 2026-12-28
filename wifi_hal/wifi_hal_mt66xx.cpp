/*
 * Minimal MediaTek CONSYS (MT66xx) legacy Wi-Fi HAL for LineageOS 18.1.
 *
 * Provides the vendor function table consumed by libwifi-hal / the
 * android.hardware.wifi@1.0 HIDL service. Driver power on/off and
 * STA/AP/P2P mode selection are handled by libwifi-hal-common writing
 * "STA"/"AP"/"P2P"/"0" to /dev/wmtWifi (WIFI_DRIVER_STATE_CTRL_PARAM and
 * WIFI_DRIVER_FW_PATH_*). Scan/connect is done by wpa_supplicant via
 * NL80211, so every extended legacy API is left on the framework stubs
 * (gscan, RTT, logger, NAN, ... report NOT_SUPPORTED/UNINITIALIZED).
 */

#include "hardware_legacy/wifi_hal.h"

#include <pthread.h>
#include <stdlib.h>
#include <string.h>

namespace {

pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t g_cond = PTHREAD_COND_INITIALIZER;
bool g_stop_requested = false;
wifi_cleaned_up_handler g_cleanup_handler = nullptr;

char g_global_handle_storage = 0;
char g_iface_handle_storage = 0;
wifi_interface_handle* g_iface_array = nullptr;

wifi_error wifi_initialize_impl(wifi_handle* handle) {
    if (!handle) {
        return WIFI_ERROR_INVALID_ARGS;
    }
    *handle = reinterpret_cast<wifi_handle>(&g_global_handle_storage);
    return WIFI_SUCCESS;
}

wifi_error wifi_wait_for_driver_ready_impl(void) {
    return WIFI_SUCCESS;
}

void wifi_cleanup_impl(wifi_handle /*handle*/, wifi_cleaned_up_handler handler) {
    pthread_mutex_lock(&g_lock);
    g_cleanup_handler = handler;
    g_stop_requested = true;
    pthread_cond_broadcast(&g_cond);
    pthread_mutex_unlock(&g_lock);
}

void wifi_event_loop_impl(wifi_handle handle) {
    pthread_mutex_lock(&g_lock);
    while (!g_stop_requested) {
        pthread_cond_wait(&g_cond, &g_lock);
    }
    wifi_cleaned_up_handler handler = g_cleanup_handler;
    g_cleanup_handler = nullptr;
    g_stop_requested = false;
    pthread_mutex_unlock(&g_lock);
    if (handler) {
        handler(handle);
    }
}

void wifi_get_error_info_impl(wifi_error /*err*/, const char** msg) {
    if (msg) {
        *msg = "mt66xx legacy hal";
    }
}

wifi_error wifi_get_ifaces_impl(wifi_handle /*handle*/, int* num_ifaces,
                                wifi_interface_handle** ifaces) {
    if (!num_ifaces || !ifaces) {
        return WIFI_ERROR_INVALID_ARGS;
    }
    if (!g_iface_array) {
        g_iface_array = static_cast<wifi_interface_handle*>(
            calloc(1, sizeof(wifi_interface_handle)));
        if (!g_iface_array) {
            return WIFI_ERROR_OUT_OF_MEMORY;
        }
        g_iface_array[0] =
            reinterpret_cast<wifi_interface_handle>(&g_iface_handle_storage);
    }
    *num_ifaces = 1;
    *ifaces = g_iface_array;
    return WIFI_SUCCESS;
}

wifi_error wifi_get_iface_name_impl(wifi_interface_handle /*iface*/, char* name,
                                    size_t size) {
    if (!name || size == 0) {
        return WIFI_ERROR_INVALID_ARGS;
    }
    strlcpy(name, "wlan0", size);
    return WIFI_SUCCESS;
}

}  // namespace

extern "C" wifi_error init_wifi_vendor_hal_func_table(wifi_hal_fn* fn) {
    if (!fn) {
        return WIFI_ERROR_UNKNOWN;
    }
    fn->wifi_initialize = wifi_initialize_impl;
    fn->wifi_wait_for_driver_ready = wifi_wait_for_driver_ready_impl;
    fn->wifi_cleanup = wifi_cleanup_impl;
    fn->wifi_event_loop = wifi_event_loop_impl;
    fn->wifi_get_error_info = wifi_get_error_info_impl;
    fn->wifi_get_ifaces = wifi_get_ifaces_impl;
    fn->wifi_get_iface_name = wifi_get_iface_name_impl;
    return WIFI_SUCCESS;
}
