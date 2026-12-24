#include "esp_system.h"
#include <stdatomic.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_log.h"
#include "esp_pm.h"
#include "esp_sleep.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include "esp_zigbee.h"
#include "ezbee/zha.h"
#include "pad.h"

#define TAG "hue-pad"
#define ZCHECK(call) do { int rc_ = (call); if (rc_ != EZB_ERR_NONE) { \
    ESP_LOGE(TAG, "%s failed: %d", #call, rc_); abort(); } } while (0)
#define VOLTS EZB_ZCL_ATTR_POWER_CONFIG_BATTERY_VOLTAGE_ID
#define PERCENT EZB_ZCL_ATTR_POWER_CONFIG_BATTERY_PERCENTAGE_REMAINING_ID
#define ALARM EZB_ZCL_ATTR_POWER_CONFIG_BATTERY_ALARM_STATE_ID
#define POWER EZB_ZCL_CLUSTER_ID_POWER_CONFIG
#define SERVER EZB_ZCL_CLUSTER_SERVER

static const gpio_num_t pins[] = {17,1,2,21,22,23,19,20,18,16};
static TaskHandle_t input_task;
static atomic_bool refresh_battery;
static int64_t ms(void) { return esp_timer_get_time()/1000; }

// Access network state only from stack callbacks or while holding the stack lock.
static bool online;
static int64_t retry_at, first_loss, last_loss;
static unsigned losses, retries;
static uint8_t volts = 0xff, percent = 0xff;
static uint32_t alarm_bits;
static uint8_t manufacturer[] = "\x07" "Hue Pad";
static uint8_t model[] = "\x0c" "HuePad-V2-ZB";

static void endpoints(void) {
    ezb_af_device_desc_t dev = ezb_af_create_device_desc();
    for (int key=1; key<=10; ++key) {
        // Preserve the original off key endpoint, leaving 10 unused.
        ezb_zha_on_off_switch_config_t cfg = EZB_ZHA_ON_OFF_SWITCH_CONFIG();
        cfg.basic_cfg.power_source = EZB_ZCL_BASIC_POWER_SOURCE_BATTERY;
        ezb_af_ep_desc_t ep = ezb_zha_create_on_off_switch(key==10 ? 11 : key, &cfg);
        if (!ep || !ezb_af_endpoint_get_cluster_desc(ep,EZB_ZCL_CLUSTER_ID_ON_OFF,EZB_ZCL_CLUSTER_CLIENT))
            abort();
        ezb_zcl_cluster_desc_t basic = ezb_af_endpoint_get_cluster_desc(ep,EZB_ZCL_CLUSTER_ID_BASIC,SERVER);
        ZCHECK(ezb_zcl_basic_cluster_desc_add_attr(basic,EZB_ZCL_ATTR_BASIC_MANUFACTURER_NAME_ID,manufacturer));
        ZCHECK(ezb_zcl_basic_cluster_desc_add_attr(basic,EZB_ZCL_ATTR_BASIC_MODEL_IDENTIFIER_ID,model));
        if (key==1) {
            ezb_zcl_cluster_desc_t p = ezb_zcl_power_config_create_cluster_desc(NULL,SERVER);
            ZCHECK(ezb_zcl_power_config_cluster_desc_add_attr(p,VOLTS,&volts));
            ZCHECK(ezb_zcl_power_config_cluster_desc_add_attr(p,PERCENT,&percent));
            ZCHECK(ezb_zcl_power_config_cluster_desc_add_attr(p,ALARM,&alarm_bits));
            ZCHECK(ezb_af_endpoint_add_cluster_desc(ep,p));
        }
        ZCHECK(ezb_af_device_add_endpoint_desc(dev,ep));
    }
    ZCHECK(ezb_af_device_desc_register(dev));
}

static void recover(void) {
    if (!online) return;
    ezb_zdo_nwk_mgmt_leave_req_t req = {0};
    req.dst_nwk_addr = ezb_nwk_get_short_address();
    req.field.rejoin = true;
    int rc = ezb_zdo_nwk_mgmt_leave_req(&req);
    ESP_LOGW(TAG,"Network rejoin requested: %d",rc);
    if (rc == EZB_ERR_NONE) {
        online = false;
        retry_at = ms()+30000;
    }
    losses = 0;
}

static void commission(void) {
    retry_at = 0;
    int mode = ezb_bdb_is_factory_new() ? EZB_BDB_MODE_NETWORK_STEERING : EZB_BDB_MODE_INITIALIZATION;
    if (ezb_bdb_start_top_level_commissioning(mode) != EZB_ERR_NONE)
        retry_at = ms()+5000;
}

static bool signal_handler(const ezb_app_signal_t *signal) {
    const void *params = ezb_app_signal_get_params(signal);
    int type = ezb_app_signal_get_type(signal);
    switch (type) {
    case EZB_ZDO_SIGNAL_SKIP_STARTUP:
        ZCHECK(ezb_bdb_start_top_level_commissioning(EZB_BDB_MODE_INITIALIZATION));
        break;
    case EZB_BDB_SIGNAL_DEVICE_FIRST_START:
    case EZB_BDB_SIGNAL_DEVICE_REBOOT:
    case EZB_BDB_SIGNAL_STEERING:
        if (!params || *(const ezb_bdb_comm_status_t *)params != EZB_BDB_STATUS_SUCCESS) {
            online = false;
            retry_at = ms() + (++retries <= 10 ? 3000 : 60000);
            ESP_LOGW(TAG,"Join failed, retry %u pending", retries);
        } else if (ezb_bdb_is_factory_new()) {
            commission();
        } else {
            online = true;
            losses = retries = 0;
            retry_at = 0;
            ESP_LOGI(TAG,"Joined, channel %u",ezb_nwk_get_current_channel());
            atomic_store(&refresh_battery,true);
        }
        break;
    case EZB_ZDO_SIGNAL_LEAVE:
        online = false;
        losses = 0;
        retry_at = ms()+30000;
        if (params && ((const ezb_zdo_signal_leave_params_t *)params)->leave_type == EZB_ZDO_LEAVE_TYPE_RESET)
            esp_zigbee_factory_reset();
        break;
    case EZB_ZDO_SIGNAL_PARENT_LOST:
        recover();
        break;
    case EZB_NWK_SIGNAL_NETWORK_STATUS:
        if (online && params && ((const ezb_nwk_signal_network_status_params_t *)params)->status ==
                EZB_NWK_NETWORK_STATUS_PARENT_LINK_FAILURE) {
            int64_t now = ms();
            if (now-last_loss > 6500) losses = 0;
            if (!losses || now-last_loss >= 2000) {
                if (!losses) first_loss = now;
                last_loss = now;
                if (++losses >= 4 && now-first_loss >= 6000) recover();
            }
        }
        break;
    }
    return true;
}

static void sent(ezb_zcl_cmd_cnf_t *result, void *ctx) {
    ESP_LOGI(TAG,"Endpoint %u transmission status 0x%02x",result->src_ep,result->status);
}

static void action(unsigned key) {
    if (!esp_zigbee_lock_acquire(pdMS_TO_TICKS(100))) {
        ESP_LOGW(TAG,"Stack busy, dropped key %u",key);
        return;
    }
    if (key==REJOIN) {
        if (online) recover();
        else if (retry_at) retry_at = ms();
    } else if (online) {
        ezb_zcl_on_off_cmd_t cmd = {0};
        cmd.cmd_ctrl.dst_addr.addr_mode = EZB_ADDR_MODE_SHORT;
        cmd.cmd_ctrl.dst_addr.u.short_addr = 0; // ZHA coordinator
        cmd.cmd_ctrl.dst_ep = 1;
        cmd.cmd_ctrl.src_ep = key==10 ? 11 : key;
        cmd.cmd_ctrl.dis_default_rsp = true;
        cmd.cmd_ctrl.cnf_ctx.cb = sent;
        int rc = key==10 ? ezb_zcl_on_off_off_cmd_req(&cmd) : ezb_zcl_on_off_on_cmd_req(&cmd);
        if (rc) ESP_LOGW(TAG,"Key %u request rejected: %d",key,rc);
    } else ESP_LOGW(TAG,"Offline, dropped key %u",key);
    esp_zigbee_lock_release();
}

static void report(uint16_t attr, void *value) {
    if (ezb_zcl_set_attr_value(1,POWER,SERVER,attr,EZB_ZCL_STD_MANUF_CODE,value,false)
            != EZB_ZCL_STATUS_SUCCESS) {
        ESP_LOGW(TAG,"Cannot set battery attribute %u",attr);
        return;
    }
    ezb_zcl_report_attr_cmd_t cmd = {0};
    cmd.cmd_ctrl.fc.direction = EZB_ZCL_CMD_DIRECTION_TO_CLI;
    cmd.cmd_ctrl.fc.dis_default_rsp = 1;
    cmd.cmd_ctrl.dst_addr.addr_mode = EZB_ADDR_MODE_SHORT;
    cmd.cmd_ctrl.dst_addr.u.short_addr = 0;
    cmd.cmd_ctrl.dst_ep = cmd.cmd_ctrl.src_ep = 1;
    cmd.cmd_ctrl.cluster_id = POWER;
    cmd.payload.attr_id = attr;
    if (ezb_zcl_report_attr_cmd_req(&cmd)) ESP_LOGW(TAG,"Battery report rejected");
}

static void monitor(void *arg) {
    adc_oneshot_unit_handle_t adc;
    adc_cali_handle_t cal;
    adc_oneshot_unit_init_cfg_t unit = {.unit_id=ADC_UNIT_1};
    adc_oneshot_chan_cfg_t chan = {.atten=ADC_ATTEN_DB_12,.bitwidth=ADC_BITWIDTH_DEFAULT};
    adc_cali_curve_fitting_config_t fit = {.unit_id=ADC_UNIT_1,.chan=ADC_CHANNEL_0,
        .atten=ADC_ATTEN_DB_12,.bitwidth=ADC_BITWIDTH_DEFAULT};
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit,&adc));
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc,ADC_CHANNEL_0,&chan));
    bool calibrated = adc_cali_create_scheme_curve_fitting(&fit,&cal)==ESP_OK;
    if (!calibrated) ESP_LOGW(TAG,"No ADC calibration, battery disabled");
    bool low = false;
    int64_t sample_at=0, heartbeat=0;
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        if (!esp_zigbee_lock_acquire(pdMS_TO_TICKS(30))) continue;
        if (!online && retry_at && ms()>=retry_at) commission();
        bool joined_now = online && atomic_exchange(&refresh_battery,false);
        bool sample = online && calibrated && (joined_now || ms()>=sample_at);
        if (joined_now) heartbeat=0;
        esp_zigbee_lock_release();
        if (!sample) continue;
        int sum=0, count=0;
        for (int i=0; i<16; ++i) {
            int raw,mv;
            if (adc_oneshot_read(adc,ADC_CHANNEL_0,&raw)==ESP_OK &&
                adc_cali_raw_to_voltage(cal,raw,&mv)==ESP_OK) { sum+=mv; ++count; }
        }
        if (!count) continue;
        int mv=2*sum/count;
        sample_at=ms()+60000;
        low=needs_charge(mv,low);
        uint8_t v=(mv+50)/100, pct=2*charge_pct(mv);
        uint32_t alarm=low ? 1 : 0;
        ESP_LOGI(TAG,"Cell %d mV, estimate %u%%, low %d",mv,pct/2,low);
        if (!esp_zigbee_lock_acquire(pdMS_TO_TICKS(100))) continue;
        if (online) {
            bool force=ms()>=heartbeat;
            if (force || volts!=v) report(VOLTS,&v);
            if (force || percent!=pct) report(PERCENT,&pct);
            if (force || alarm_bits!=alarm) report(ALARM,&alarm);
            volts=v; percent=pct; alarm_bits=alarm;
            if (force) heartbeat=ms()+900000;
        }
        esp_zigbee_lock_release();
    }
}

static void wake_key(void *arg) {
    gpio_intr_disable((gpio_num_t)(uintptr_t)arg);
    BaseType_t wake = pdFALSE;
    vTaskNotifyGiveFromISR(input_task,&wake);
    if (wake) portYIELD_FROM_ISR();
}

static void buttons(void *arg) {
    input_task=xTaskGetCurrentTaskHandle();
    ESP_ERROR_CHECK(gpio_install_isr_service(0));
    for (unsigned i=0;i<10;i++) {
        gpio_num_t pin=pins[i];
        gpio_config_t cfg={.pin_bit_mask=1ULL<<pin,.mode=GPIO_MODE_INPUT,
            .pull_up_en=GPIO_PULLUP_ENABLE,.intr_type=GPIO_INTR_LOW_LEVEL};
        ESP_ERROR_CHECK(gpio_config(&cfg));
        ESP_ERROR_CHECK(gpio_wakeup_enable(pin,GPIO_INTR_LOW_LEVEL));
        ESP_ERROR_CHECK(gpio_isr_handler_add(pin,wake_key,(void *)(uintptr_t)pin));
    }
    ESP_ERROR_CHECK(esp_sleep_enable_gpio_wakeup());
    pad_t pad={0};
    while (true) {
        unsigned mask=0;
        for (int i=0;i<10;i++) if (!gpio_get_level(pins[i])) mask |= 1u<<i;
        unsigned key=pad_tick(&pad,mask,ms());
        if (key) {
            ESP_LOGI(TAG,"Key action %u",key);
            action(key);
        }
        if (mask || pad.stable) {
            vTaskDelay(pdMS_TO_TICKS(5));
        } else {
            // Level triggering also catches a press between sampling and blocking.
            for (int i=0;i<10;i++) gpio_intr_enable(pins[i]);
            ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        }
    }
}

static void radio(void *arg) {
    esp_zigbee_config_t config={
        .platform_config={.storage_partition_name="nvs",
            .radio_config={.radio_mode=ESP_ZIGBEE_RADIO_MODE_NATIVE}},
        .device_config={.device_type=EZB_NWK_DEVICE_TYPE_END_DEVICE,
            .zed_config={.ed_timeout=EZB_NWK_ED_TIMEOUT_64MIN,.keep_alive=3000}}
    };
    ESP_ERROR_CHECK(esp_zigbee_init(&config));
    ezb_nwk_set_rx_on_when_idle(false);
    ZCHECK(ezb_app_signal_add_handler(signal_handler));
    ZCHECK(ezb_bdb_set_primary_channel_set(0x07fff800u));
    ezb_af_node_power_desc_t power={
        .current_power_mode=EZB_AF_NODE_POWER_MODE_SYNC_ON_WHEN_IDLE,
        .available_power_sources=EZB_AF_NODE_POWER_SOURCE_RECHARGEABLE_BATTERY,
        .current_power_source=EZB_AF_NODE_POWER_SOURCE_RECHARGEABLE_BATTERY,
        .current_power_source_level=EZB_AF_NODE_POWER_SOURCE_LEVEL_100_PERCENT,
    };
    ZCHECK(ezb_af_set_node_power_desc(&power));
    endpoints();
    ESP_ERROR_CHECK(esp_zigbee_start(false));
    if (xTaskCreate(buttons,"buttons",4096,NULL,4,NULL)!=pdPASS ||
        xTaskCreate(monitor,"battery",4096,NULL,3,NULL)!=pdPASS) abort();
    esp_zigbee_launch_mainloop();
    abort();
}

void app_main(void) {
    ESP_ERROR_CHECK(nvs_flash_init());
    esp_pm_config_t pm={.max_freq_mhz=160,.min_freq_mhz=40,.light_sleep_enable=true};
    ESP_ERROR_CHECK(esp_pm_configure(&pm));
    ESP_LOGI(TAG,"V2 native remote, reset reason %d",esp_reset_reason());
    if (xTaskCreate(radio,"zigbee",8192,NULL,5,NULL)!=pdPASS) abort();
}

