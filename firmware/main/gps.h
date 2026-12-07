#pragma once

#include <stdbool.h>
#include "esp_err.h"

typedef struct {
    bool has_fix;
    int satellites;
    double latitude;
    double longitude;
} gps_data_t;

// Set up the UART that the GPS module is connected to
esp_err_t gps_init(void);

// Read new bytes from the GPS. Returns true when a GGA line was parsed into data
bool gps_read(gps_data_t *data);

// Parse one NMEA GGA sentence (used by gps_read, also handy for tests)
bool gps_parse_gga(const char *sentence, gps_data_t *data);
