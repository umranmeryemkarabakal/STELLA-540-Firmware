#include "driver/temperature_sensor.h"

temperature_sensor_handle_t temp_sensor = NULL;

void setup() {
  Serial.begin(115200);

  temperature_sensor_config_t temp_sensor_config =
      TEMPERATURE_SENSOR_CONFIG_DEFAULT(-10, 80);

  ESP_ERROR_CHECK(temperature_sensor_install(&temp_sensor_config, &temp_sensor));
  ESP_ERROR_CHECK(temperature_sensor_enable(temp_sensor));
}

void loop() {
  float tsens_out;
  ESP_ERROR_CHECK(temperature_sensor_get_celsius(temp_sensor, &tsens_out));

  Serial.print("Çip Sıcaklığı: ");
  Serial.print(tsens_out);
  Serial.println(" °C");

  delay(1000);