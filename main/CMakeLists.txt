idf_component_register(SRCS "main.c"
                                "ble/ble_gap.c"
                                "ble/gatt_svr.c"
                                "ble/gatt_helpers.c"
                                "mock/mock_data.c"
                                "mock/mock_engine.c"
                                "drivers/led_indicator.c"
                       INCLUDE_DIRS "." "ble" "mock" "drivers")
