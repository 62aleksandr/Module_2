// pio test -f test_integration -v
#include <unity.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "calculator.h"

static QueueHandle_t data_queue = NULL;

// Выполняется перед тестом: поднимаем NVS-память и создаем очередь FreeRTOS
void setUp(void)
{
	esp_err_t err = nvs_flash_init();
	if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND)
	{
		nvs_flash_erase();
		err = nvs_flash_init();
	}
	TEST_ASSERT_EQUAL(ESP_OK, err);

	data_queue = xQueueCreate(5, sizeof(float));
	TEST_ASSERT_NOT_NULL(data_queue);
}

// Выполняется после теста: удаляем очередь и очищаем тестовый раздел NVS
void tearDown(void)
{
	if (data_queue != NULL)
	{
		vQueueDelete(data_queue);
		data_queue = NULL;
	}
	nvs_flash_deinit();
}

// Имитация фоновой задачи-датчика: считает среднее и кладет в очередь
static void sensor_worker_task(void *arg)
{
	float raw_samples[] = {24.0f, 26.0f, -999.0f}; // Ожидаем среднее 25.0
	float avg = 0.0f;

	if (calc_valid_average(raw_samples, 3, &avg))
	{
		xQueueSend(data_queue, &avg, pdMS_TO_TICKS(100));
	}
	vTaskDelete(NULL); // Задача завершает сама себя
}

void test_sensor_queue_to_nvs_pipeline(void)
{
	// 1. Запускаем параллельную задачу FreeRTOS
	BaseType_t task_ok = xTaskCreate(sensor_worker_task, "worker", 4096, NULL, 5, NULL);
	TEST_ASSERT_EQUAL(pdPASS, task_ok);

	// 2. Ждем результат из очереди (до 500 мс)
	float received_avg = 0.0f;
	BaseType_t recv_ok = xQueueReceive(data_queue, &received_avg, pdMS_TO_TICKS(500));
	TEST_ASSERT_EQUAL(pdTRUE, recv_ok);
	TEST_ASSERT_FLOAT_WITHIN(0.01f, 25.0f, received_avg);

	// 3. Сохраняем полученное число в реальную флеш-память NVS
	nvs_handle_t my_handle;
	TEST_ASSERT_EQUAL(ESP_OK, nvs_open("test_storage", NVS_READWRITE, &my_handle));

	// NVS не хранит float напрямую, сохраняем как бинарный блок (blob)
	TEST_ASSERT_EQUAL(ESP_OK, nvs_set_blob(my_handle, "last_avg", &received_avg, sizeof(float)));
	TEST_ASSERT_EQUAL(ESP_OK, nvs_commit(my_handle));
	nvs_close(my_handle);

	// 4. Снова открываем NVS и проверяем, что данные реально записались во флеш
	float read_back_avg = 0.0f;
	size_t required_size = sizeof(float);
	TEST_ASSERT_EQUAL(ESP_OK, nvs_open("test_storage", NVS_READONLY, &my_handle));
	TEST_ASSERT_EQUAL(ESP_OK, nvs_get_blob(my_handle, "last_avg", &read_back_avg, &required_size));
	nvs_close(my_handle);

	TEST_ASSERT_FLOAT_WITHIN(0.01f, 25.0f, read_back_avg);
}

void app_main(void)
{
	vTaskDelay(pdMS_TO_TICKS(2000)); // Пауза для стабильного захвата USB Serial на S3
	UNITY_BEGIN();
	RUN_TEST(test_sensor_queue_to_nvs_pipeline);
	UNITY_END();
}