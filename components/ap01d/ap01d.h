#pragma once

#include "esphome/core/component.h"
#include "esphome/core/log.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/sensor/sensor.h"

#include "esphome/components/ap01d_core/ap01d_core.h"

namespace esphome {
namespace ap01d {

class AP01DComponent final : public PollingComponent {
 public:
  void setup() override;
  void update() override;
  void dump_config() override;

  void set_direct_link_pin(uint8_t pin) { this->core_.set_direct_link_pin(pin); }
  void set_serin_pin(uint8_t pin) { this->core_.set_serin_pin(pin); }

  void set_motion_threshold(int16_t threshold) { this->core_.set_motion_threshold(threshold); }
  void set_required_hits(uint8_t hits) { this->core_.set_required_hits(hits); }
  void set_motion_hold_ms(uint32_t ms) { this->core_.set_motion_hold_ms(ms); }

  void set_pyq_threshold(uint8_t value) { this->core_.set_pyq_threshold(value); }
  void set_blind_time(uint8_t value) { this->core_.set_blind_time(value); }
  void set_pulse_counter(uint8_t value) { this->core_.set_pulse_counter(value); }
  void set_window_time(uint8_t value) { this->core_.set_window_time(value); }
  void set_hpf_cutoff(uint8_t value) { this->core_.set_hpf_cutoff(value); }
  void set_count_mode(uint8_t value) { this->core_.set_count_mode(value); }

  void set_motion_binary_sensor(binary_sensor::BinarySensor *sens) {
    this->motion_binary_sensor_ = sens;
  }

  void set_config_ok_binary_sensor(binary_sensor::BinarySensor *sens) {
    this->config_ok_binary_sensor_ = sens;
  }

  void set_pir_bpf_sensor(sensor::Sensor *sens) {
    this->pir_bpf_sensor_ = sens;
  }

  void set_adc_raw_sensor(sensor::Sensor *sens) {
    this->adc_raw_sensor_ = sens;
  }

 protected:
  AP01DCore core_;

  binary_sensor::BinarySensor *motion_binary_sensor_{nullptr};
  binary_sensor::BinarySensor *config_ok_binary_sensor_{nullptr};

  sensor::Sensor *pir_bpf_sensor_{nullptr};
  sensor::Sensor *adc_raw_sensor_{nullptr};
};

}  // namespace ap01d
}  // namespace esphome
