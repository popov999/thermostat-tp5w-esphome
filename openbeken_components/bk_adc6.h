// For ESPHome 2026.12.1

#pragma once
#include <Arduino.h>

extern "C" {
#include <include.h>
#include <typedef.h>
#include <saradc_pub.h>
#include <drv_model_pub.h>
#include <gpio_pub.h>
}

inline uint16_t read_bk_adc_channel(uint8_t channel, bool relay_on, bool led1_on, bool led2_on) {
  static uint16_t adcData[1] = {0};
  static uint16_t last_valid_adc = 1430;  // Запасное значение ~24.3°C на случай занятости АЦП
  static bool busy = false;

  if (busy) {
    return last_valid_adc;
  }
  busy = true;

  UINT32 status = 0;
  saradc_desc_t adc;

  saradc_config_param_init(&adc);
  adc.channel = channel;  // 6 = P21 (ADC6)
  adc.mode = (ADC_CONFIG_MODE_CONTINUE << 0) | (ADC_CONFIG_MODE_4CLK_DELAY << 2);
  adc.pData = adcData;
  adc.data_buff_size = 1;

  DD_HANDLE handle = ddev_open((char *)SARADC_DEV_NAME, &status, (uint32_t)&adc);
  if (handle != DD_HANDLE_UNVALID && status == SARADC_SUCCESS) {
    uint32_t timeout = 5000;
    while (adc.has_data == 0 && timeout > 0) {
      timeout--;
    }
    if (adc.has_data != 0 && adcData[0] > 0 && adcData[0] < 4095) {
      last_valid_adc = adcData[0];
    }
    uint8_t run_stop = 0;
    ddev_control(handle, SARADC_CMD_RUN_OR_STOP_ADC, &run_stop);
    ddev_close(handle);
  } else if (handle != DD_HANDLE_UNVALID) {
    ddev_close(handle);
  }

  // Восстанавливаем режим OUTPUT и состояния пинов
  bk_gpio_config_output(GPIO20);
  bk_gpio_output(GPIO20, relay_on ? 1 : 0);

  bk_gpio_config_output(GPIO9);
  bk_gpio_output(GPIO9, led1_on ? 0 : 1);

  bk_gpio_config_output(GPIO8);
  bk_gpio_output(GPIO8, led2_on ? 0 : 1);

  bk_gpio_config_output(GPIO14);
  bk_gpio_config_output(GPIO16);
  bk_gpio_config_output(GPIO15);
  bk_gpio_output(GPIO15, 1);
  bk_gpio_config_output(GPIO28);

  busy = false;
  return last_valid_adc;
}

