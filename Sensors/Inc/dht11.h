#pragma once

#include "main.h"

typedef struct {
    uint8_t temperature;
    uint8_t humidity;
} Struct_DHT11;

extern Struct_DHT11 DHT11_reading;

// Define the GPIO Port and Pin for the DHT11 sensor

typedef enum
{
    DHT11_OK,
    DHT11_ERROR_CHECKSUM,
    DHT11_ERROR_RESPONSE,
    DHT11_ERROR_TIMEOUT
  } DHT11_StatusTypeDef;

void DHT11_init(void);
DHT11_StatusTypeDef DHT11_read(Struct_DHT11 *DHT11);
