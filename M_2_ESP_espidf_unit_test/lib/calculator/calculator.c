#include "calculator.h"

int addition(int a, int b)
{
	return a + b;
}

bool calc_valid_average(const float *samples, size_t count, float *out_avg)
{
	if (samples == NULL || out_avg == NULL || count == 0)
	{
		return false;
	}

	float sum = 0.0f;
	size_t valid_count = 0;

	for (size_t i = 0; i < count; i++)
	{
		if (samples[i] > -100.0f)
		{ // Отсекаем сбои датчика
			sum += samples[i];
			valid_count++;
		}
	}

	if (valid_count == 0)
	{
		return false;
	}

	*out_avg = sum / valid_count;
	return true;
}