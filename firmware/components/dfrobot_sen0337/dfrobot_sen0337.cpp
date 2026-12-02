#include "dfrobot_sen0337.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include <cmath>

namespace esphome {
namespace dfrobot_sen0337 {

static const char *const TAG = "dfrobot_sen0337";

static const uint8_t HEADER[] = {0x57, 0x00, 0xFF, 0x00};

void DFRobotSEN0337Component::setup() {
  ESP_LOGCONFIG(TAG, "Setting up DFRobot SEN0337...");
}

void DFRobotSEN0337Component::dump_config() {
  ESP_LOGCONFIG(TAG, "DFRobot SEN0337:");
  LOG_SENSOR("  ", "Distance", this->distance_sensor_);
  LOG_SENSOR("  ", "Signal Strength", this->signal_strength_sensor_);
  this->check_uart_settings(115200);
}

void DFRobotSEN0337Component::loop() {
  while (this->available()) {
    uint8_t byte;
    this->read_byte(&byte);

    if (!this->header_found_) {
      // Shift bytes looking for header match
      if (this->buffer_index_ < 4) {
        this->buffer_[this->buffer_index_] = byte;
        if (this->buffer_[this->buffer_index_] == HEADER[this->buffer_index_]) {
          this->buffer_index_++;
          if (this->buffer_index_ == 4) {
            this->header_found_ = true;
          }
        } else {
          // Reset: check if this byte could be start of header
          this->buffer_index_ = (byte == HEADER[0]) ? 1 : 0;
          if (byte == HEADER[0]) {
            this->buffer_[0] = byte;
          }
        }
      }
    } else {
      this->buffer_[this->buffer_index_++] = byte;
      if (this->buffer_index_ == FRAME_SIZE) {
        this->process_frame_();
        this->buffer_index_ = 0;
        this->header_found_ = false;
      }
    }
  }
}

void DFRobotSEN0337Component::process_frame_() {
  // Verify checksum: sum of bytes 0-14, masked to 8 bits
  uint8_t checksum = 0;
  for (uint8_t i = 0; i < FRAME_SIZE - 1; i++) {
    checksum += this->buffer_[i];
  }
  if (checksum != this->buffer_[FRAME_SIZE - 1]) {
    ESP_LOGW(TAG, "Checksum failed: expected 0x%02X, got 0x%02X", this->buffer_[FRAME_SIZE - 1], checksum);
    return;
  }

  uint8_t status = this->buffer_[11];
  uint32_t raw_dist = static_cast<uint32_t>(this->buffer_[8]) |
                      (static_cast<uint32_t>(this->buffer_[9]) << 8) |
                      (static_cast<uint32_t>(this->buffer_[10]) << 16);
  if (raw_dist & 0x800000U) {
    raw_dist |= 0xFF000000U;
  }
  int32_t distance_mm = static_cast<int32_t>(raw_dist);
  uint16_t signal_strength = static_cast<uint16_t>(this->buffer_[12]) |
                             (static_cast<uint16_t>(this->buffer_[13]) << 8);

  const uint32_t now = millis();
  const bool is_valid = (status == 0 && distance_mm >= 0);
  if (this->has_published_ && (is_valid == this->last_valid_) && (now - this->last_publish_ms_ < 80)) {
    return;
  }
  this->has_published_ = true;
  this->last_valid_ = is_valid;
  this->last_publish_ms_ = now;

  if (!is_valid) {
    ESP_LOGD(TAG, "Distance status not valid: status=%u, distance_mm=%ld", status, static_cast<long>(distance_mm));
    if (this->distance_sensor_ != nullptr) {
      this->distance_sensor_->publish_state(NAN);
    }
    if (this->signal_strength_sensor_ != nullptr) {
      this->signal_strength_sensor_->publish_state(NAN);
    }
    return;
  }

  if (this->distance_sensor_ != nullptr) {
    float distance_m = distance_mm / 1000.0f;
    this->distance_sensor_->publish_state(distance_m);
  }

  if (this->signal_strength_sensor_ != nullptr) {
    this->signal_strength_sensor_->publish_state(signal_strength);
  }
}

}  // namespace dfrobot_sen0337
}  // namespace esphome
