#pragma once
#include <stddef.h>
#include <stdbool.h>

int addition(int a, int b);

// Считает среднее по массиву, игнорируя значения <= -100 (ошибка датчика).
// Возвращает true, если есть хотя бы один валидный замер, иначе false.
bool calc_valid_average(const float *samples, size_t count, float *out_avg);