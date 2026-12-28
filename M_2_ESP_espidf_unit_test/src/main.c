#include <stdio.h>
#include "calculator.h"
#include "esp_heap_caps.h"

void app_main(void)
{
	printf("Result: %d\n", addition(2, 3));
	printf("PSRAM total: %u bytes\n",
		   (unsigned)heap_caps_get_total_size(MALLOC_CAP_SPIRAM));
}