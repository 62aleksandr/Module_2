// pio test -f test_unity -v
// pio device list

#include <unity.h>
#include "calculator.h"

static float result_avg; // Общая переменная для тестов

void setUp(void)
{
	result_avg = 0.0f; // Сбрасываем перед каждым тестом
}

void tearDown(void) {}

void test_average_normal_data(void)
{
	float data[] = {20.0f, 22.0f, 24.0f};
	bool ok = calc_valid_average(data, 3, &result_avg);

	TEST_ASSERT_TRUE(ok);
	TEST_ASSERT_FLOAT_WITHIN(0.01f, 22.0f, result_avg); // Проверка float с допуском 0.01
}

void test_average_ignores_sensor_errors(void)
{
	float data[] = {20.0f, -999.0f, 30.0f}; // -999.0f должно проигнорироваться
	bool ok = calc_valid_average(data, 3, &result_avg);

	TEST_ASSERT_TRUE(ok);
	TEST_ASSERT_FLOAT_WITHIN(0.01f, 25.0f, result_avg);
}

void test_average_invalid_inputs(void)
{
	float data[] = {-999.0f, -150.0f};

	// Все значения битые -> должно вернуть false
	TEST_ASSERT_FALSE(calc_valid_average(data, 2, &result_avg));
	// Передали NULL вместо массива -> не должно упасть в Guru Meditation Error
	TEST_ASSERT_FALSE(calc_valid_average(NULL, 2, &result_avg));
}

void app_main(void)
{
	UNITY_BEGIN();
	RUN_TEST(test_average_normal_data);
	RUN_TEST(test_average_ignores_sensor_errors);
	RUN_TEST(test_average_invalid_inputs);
	UNITY_END();
}