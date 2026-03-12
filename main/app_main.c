/*
 * ESP32-S3 RNDIS Wi-Fi Bridge
 * Using TinyUSB and direct L2 bridging
 */

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "esp_log.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "esp_wifi_default.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_check.h"
#include "tusb.h"
#include "tinyusb_net.h"
#include "esp_private/wifi.h"
#include "tinyusb.h"
#include "tinyusb_default_config.h"
#include "esp_mac.h"
#include "class/net/net_device.h"

static const char *TAG = "S3_RNDIS_BRIDGE";

// Required by TinyUSB network device class
uint8_t tud_network_mac_address[6] = {0};

static bool s_is_wifi_connected = false;

/*
 * Callback for packets received from USB (PC -> ESP32)
 * We send these packets directly to the Wi-Fi interface.
 */
static esp_err_t usb_recv_callback(void *buffer, uint16_t len, void *ctx)
{
    if (s_is_wifi_connected) {
        // Direct L2 injection into Wi-Fi Station interface
        esp_wifi_internal_tx(WIFI_IF_STA, buffer, len);
    }
    return ESP_OK;
}

/*
 * Callback to free the Wi-Fi RX buffer after it's sent to USB
 */
static void wifi_pkt_free(void *eb, void *ctx)
{
    esp_wifi_internal_free_rx_buffer(eb);
}

/*
 * Callback for packets received from Wi-Fi (AP -> ESP32)
 * We send these packets directly to the USB RNDIS interface.
 */
static esp_err_t pkt_wifi2usb(void *buffer, uint16_t len, void *eb)
{
    // Synchronously send packet to USB
    if (tinyusb_net_send_sync(buffer, len, eb, portMAX_DELAY) != ESP_OK) {
        esp_wifi_internal_free_rx_buffer(eb);
    }
    return ESP_OK;
}

static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGI(TAG, "WiFi STA disconnected. Reconnecting...");
        s_is_wifi_connected = false;
        // Unregister Wi-Fi RX callback when disconnected
        esp_wifi_internal_reg_rxcb(WIFI_IF_STA, NULL);
        // Set USB link state to down
        tud_network_link_state(0, false);
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_CONNECTED) {
        ESP_LOGI(TAG, "WiFi STA connected.");
        // Register Wi-Fi RX callback to bridge packets to USB
        esp_wifi_internal_reg_rxcb(WIFI_IF_STA, pkt_wifi2usb);
        s_is_wifi_connected = true;
        // Set USB link state to up
        tud_network_link_state(0, true);
    }
}

static void start_wifi(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = CONFIG_ESP_WIFI_SSID,
            .password = CONFIG_ESP_WIFI_PASSWORD,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
}

void app_main(void)
{
    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_LOGI(TAG, "Initializing USB RNDIS...");

    const tinyusb_config_t tusb_cfg = TINYUSB_DEFAULT_CONFIG();
    ESP_ERROR_CHECK(tinyusb_driver_install(&tusb_cfg));

    tinyusb_net_config_t net_config = {
        .on_recv_callback = usb_recv_callback,
        .free_tx_buffer = wifi_pkt_free,
        .user_context = NULL
    };
    
    // Use Wi-Fi MAC address for USB network interface to keep it consistent
    esp_read_mac(net_config.mac_addr, ESP_MAC_WIFI_STA);
    
    ESP_ERROR_CHECK(tinyusb_net_init(&net_config));
    tud_network_link_state(0, false); // Initialize with link down

    ESP_LOGI(TAG, "Initializing Wi-Fi...");
    start_wifi();

    ESP_LOGI(TAG, "Bridge started. PC will see a new network interface.");
}
