#pragma once
#include <stdio.h>
#define ESP_LOGE(t,...) do { (void)(t); if (0) printf(__VA_ARGS__); } while(0)
#define ESP_LOGI(t,...) ESP_LOGE(t,__VA_ARGS__)
