// The LC76G on the round board answered the ESP-IDF command-link driver
// in the isolated Waveshare test. Arduino 3.3.10's new master driver failed
// reads at 0x54 with ESP_ERR_INVALID_STATE. The two drivers cannot coexist.
// Keep Wire's normal locking and use one command-link bus for all sensors.
#ifndef TP_BOARD_206
#include <esp32-hal-i2c.h>
#include <driver/i2c.h>

static i2c_config_t config;
static bool initialized;

bool i2cIsInit(uint8_t bus) { return !bus && initialized; }

esp_err_t i2cInit(uint8_t bus, int8_t sda, int8_t scl, uint32_t hz) {
  if (bus) return ESP_ERR_NOT_SUPPORTED;
  if (initialized) return ESP_OK;
  config.mode = I2C_MODE_MASTER;
  config.sda_io_num = (gpio_num_t)sda;
  config.scl_io_num = (gpio_num_t)scl;
  config.sda_pullup_en = GPIO_PULLUP_ENABLE;
  config.scl_pullup_en = GPIO_PULLUP_ENABLE;
  config.master.clk_speed = hz ? hz : 100000;
  esp_err_t err = i2c_param_config(I2C_NUM_0, &config);
  if (err == ESP_OK) err = i2c_driver_install(I2C_NUM_0, I2C_MODE_MASTER, 0, 0, 0);
  initialized = err == ESP_OK;
  return err;
}

esp_err_t i2cDeinit(uint8_t bus) {
  if (!i2cIsInit(bus)) return ESP_ERR_INVALID_STATE;
  esp_err_t err = i2c_driver_delete(I2C_NUM_0);
  if (err == ESP_OK) initialized = false;
  return err;
}

esp_err_t i2cGetClock(uint8_t bus, uint32_t *hz) {
  if (!i2cIsInit(bus) || !hz) return ESP_ERR_INVALID_ARG;
  *hz = config.master.clk_speed;
  return ESP_OK;
}

esp_err_t i2cSetClock(uint8_t bus, uint32_t hz) {
  if (!i2cIsInit(bus) || !hz) return ESP_ERR_INVALID_ARG;
  i2c_config_t next = config;
  next.master.clk_speed = hz;
  esp_err_t err = i2c_param_config(I2C_NUM_0, &next);
  if (err == ESP_OK) config = next;
  return err;
}

esp_err_t i2cWrite(uint8_t bus, uint16_t addr, const uint8_t *buf, size_t n, uint32_t ms) {
  if (!i2cIsInit(bus)) return ESP_ERR_INVALID_STATE;
  if (n) return i2c_master_write_to_device(I2C_NUM_0, addr, buf, n, pdMS_TO_TICKS(ms));
  // Wire.endTransmission() with no payload is an address probe.
  i2c_cmd_handle_t cmd = i2c_cmd_link_create();
  if (!cmd) return ESP_ERR_NO_MEM;
  i2c_master_start(cmd);
  i2c_master_write_byte(cmd, addr << 1, true);
  i2c_master_stop(cmd);
  esp_err_t err = i2c_master_cmd_begin(I2C_NUM_0, cmd, pdMS_TO_TICKS(ms));
  i2c_cmd_link_delete(cmd);
  return err;
}

esp_err_t i2cRead(uint8_t bus, uint16_t addr, uint8_t *buf, size_t n, uint32_t ms, size_t *read) {
  if (!i2cIsInit(bus)) return ESP_ERR_INVALID_STATE;
  esp_err_t err = i2c_master_read_from_device(I2C_NUM_0, addr, buf, n, pdMS_TO_TICKS(ms));
  *read = err == ESP_OK ? n : 0;
  return err;
}

esp_err_t i2cWriteReadNonStop(uint8_t bus, uint16_t addr, const uint8_t *tx, size_t tn,
                              uint8_t *rx, size_t rn, uint32_t ms, size_t *read) {
  if (!i2cIsInit(bus)) return ESP_ERR_INVALID_STATE;
  esp_err_t err = i2c_master_write_read_device(I2C_NUM_0, addr, tx, tn, rx, rn, pdMS_TO_TICKS(ms));
  *read = err == ESP_OK ? rn : 0;
  return err;
}
#endif
