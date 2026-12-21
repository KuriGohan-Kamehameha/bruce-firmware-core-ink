// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstring>
#include "esp_ota_ops.h"
#include "esp_system.h"

inline esp_err_t bootNoModem()
{
    const esp_partition_t *running = esp_ota_get_running_partition();
    if (!running || running->subtype != ESP_PARTITION_SUBTYPE_APP_OTA_0 ||
        std::strcmp(running->label, "app0") != 0) return ESP_ERR_INVALID_STATE;
    const esp_partition_t *receiver = esp_partition_find_first(
        ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_1, "nomodem");
    if (!receiver) return ESP_ERR_NOT_FOUND;
    esp_app_desc_t description = {};
    const esp_err_t status = esp_ota_get_partition_description(receiver, &description);
    if (status != ESP_OK) return status;
    if (std::strncmp(description.project_name, "nomodem_bruce", sizeof(description.project_name)) != 0)
        return ESP_ERR_INVALID_STATE;
    return esp_ota_set_boot_partition(receiver);
}
