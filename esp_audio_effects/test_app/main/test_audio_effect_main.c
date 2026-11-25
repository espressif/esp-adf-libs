#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "unity.h"
#include "unity_test_runner.h"
#include "unity_test_utils_memory.h"
#include "sdkconfig.h"

#if CONFIG_ESP_WIFI_REMOTE_LIBRARY_HOSTED
/* ESP-Hosted + wifi_fs HTTP UT retain WiFi/SDIO allocations after cleanup on P4 */
#define LEAKS          (32768)
#else
#define LEAKS          (400)
#endif

void setUp(void)
{
    unity_utils_record_free_mem();
}

void tearDown(void)
{
    unity_utils_evaluate_leaks_direct(LEAKS);
}

void app_main(void)
{
    unity_run_menu();
}
