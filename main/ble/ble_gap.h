#ifndef BLE_GAP_H
#define BLE_GAP_H

#include <stdint.h>

void bq_ble_gap_init(void);
void bq_ble_gap_advertise_start(void);
uint16_t bq_ble_get_conn_handle(void);

#endif
