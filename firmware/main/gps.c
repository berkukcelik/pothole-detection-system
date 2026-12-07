#include "gps.h"
#include <stdlib.h>
#include <string.h>
#include "driver/uart.h"

#define GPS_UART        UART_NUM_2
#define GPS_TX_PIN      17
#define GPS_RX_PIN      16
#define GPS_BAUD_RATE   9600
#define GPS_RX_BUF_SIZE 2048
#define GGA_MAX_LEN     100
#define GGA_MAX_FIELDS  16
// GGA Sentence 
// $GPGGA,123519.00,4021.1234,N,02758.5678,E,1,08,0.9,545.4,M,46.9,M,,*47
/*
Saat (UTC): 12:35:19
4021.1234 -> enlem (40 derece 21.1234 dakika)
N -> north 
02758.5678 -> boylam 
E -> east 
1 -> boolean. konum bulundu ise 1 
08 -> uydu sayisi 
0.9,545.4,M,46.9,M,, -> yükseklik ve genel hassasiyet bilgileri 
*47 
*/

// NMEA gives position as "ddmm.mmmm" (degrees + minutes).
// This turns it into plain degrees, like 40.3521

static double nmea_to_degrees(const char* value) {
    double raw = atof(value); 
    int degrees = (int) (raw / 100); 
    double minutes = raw - (degrees * 100); 
    return degrees + (minutes / 60); 
}

bool gps_parse_gga(const char *sentence, gps_data_t *data)
{
    // Must look like "$GPGGA,..." or "$GNGGA,..."
    if (strlen(sentence) < 7 || sentence[0] != '$' || strncmp(&sentence[3], "GGA,", 4) != 0) {
        return false;
    }
    char buffer[GGA_MAX_LEN]; 
    // Last character should be : '\0'
    strncpy(buffer,sentence,sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1 ] = '\0'; 
    
    char *fields[GGA_MAX_FIELDS];
    int count = 0;
    fields[count++] = buffer;
    for (char *p = buffer; *p != '\0' && count < GGA_MAX_FIELDS; p++) {
        if (*p == ',') {
            *p = '\0';
            fields[count++] = p + 1;
        }
    }
    if (count < 8) {
        return false;
    }

    data->satellites = atoi(fields[7]);
    data->has_fix = atoi(fields[6]) > 0;
    if (!data->has_fix) {
        return true;
    }

    data->latitude = nmea_to_degrees(fields[2]);
    if (fields[3][0] == 'S') {
        data->latitude = -data->latitude;
    }

    data->longitude = nmea_to_degrees(fields[4]);
    if (fields[5][0] == 'W') {
        data->longitude = -data->longitude;
    }

    return true;
}

// Characters of the NMEA line we are building, kept between gps_read() calls
static char line[GGA_MAX_LEN];
static int line_len = 0;

esp_err_t gps_init(void)
{
    uart_config_t uart_config = {
        .baud_rate = GPS_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    esp_err_t err = uart_driver_install(GPS_UART, GPS_RX_BUF_SIZE, 0, 0, NULL, 0);
    if (err != ESP_OK) {
        return err;
    }
    err = uart_param_config(GPS_UART, &uart_config);
    if (err != ESP_OK) {
        return err;
    }
    return uart_set_pin(GPS_UART, GPS_TX_PIN, GPS_RX_PIN,
                        UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
}

bool gps_read(gps_data_t *data)
{
    uint8_t c;

    // Take bytes one by one, without waiting, until nothing is left
    while (uart_read_bytes(GPS_UART, &c, 1, 0) == 1) {
        if (c == '\r') {
            continue;
        }
        if (c == '\n') {
            line[line_len] = '\0';
            line_len = 0;
            if (gps_parse_gga(line, data)) {
                return true;
            }
            continue;
        }
        // Line too long, probably garbage: start over
        if (line_len >= GGA_MAX_LEN - 1) {
            line_len = 0;
        }
        line[line_len++] = (char)c;
    }
    return false;
}
