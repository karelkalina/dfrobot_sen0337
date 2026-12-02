# SEN0337 Distance Sensor

This repository contains the configuration and ROS 2 driver for the SEN0337 distance sensor.

## Directory Structure
- `firmware/`: Contains the ESPHome configuration (`atomlite-distance.yaml`) and related files for the [Atom Lite board](https://shop.m5stack.com/products/atom-lite-esp32-development-kit) to the [SEN0337 sensor](https://wiki.dfrobot.com/TOF_Laser_Range_Finder_SKU_SEN0337).

- `ros_node/`: Contains the `sen0337_driver` ROS 2 package to interface with the sensor over HTTP.

## Sensor Wiring

| Sensor Wire (New / Old Batch) | Jumper Wire | M5 Grove Cable | Atom Lite Pin | Function                  |
| ----------------------------- | ----------- | -------------- | ------------- | ------------------------- |
| Red (VCC)                     | Red         | Red            | 5V            | Power supply (3.7–5.2 V)  |
| Black (GND)                   | Brown       | Black          | GND           | Ground                    |
| Blue (Old: Yellow) / RXD      | Yellow      | Yellow         | GPIO26        | ESP32 TX (UART TX -> RXD) |
| Green (Old: White) / TXD      | White       | White          | GPIO32        | ESP32 RX (UART RX <- TXD) |

> Note: DFRobot updated the SEN0337 wire colors on newer hardware batches (Blue/Green for RXD/TXD instead of Yellow/White, and verify Red/Black polarity against your sensor board silkscreen on older revisions).
>
> UART is configured for **115200 bps** in `firmware/atomlite-distance.yaml` and `dfrobot_sen0337.cpp`. Factory-default SEN0337 (TOFSense) units ship at **921600 bps**, so either configure the sensor to 115200 bps or update `baud_rate` / `check_uart_settings()` accordingly.

For reference, see [Atom Lite Documentation](https://docs.m5stack.com/en/core/Atom-Lite), [M5 Grove Cable](https://docs.m5stack.com/en/accessory/cable/grove_cable), and [SEN0337 Wiki](https://wiki.dfrobot.com/TOF_Laser_Range_Finder_SKU_SEN0337).

## Build and Flash Instructions

Run from the `firmware/` directory:
```bash
pixi run compile
pixi run upload
```

## Network Configuration

The sensor is configured to use a static IP address (`192.168.105.67`) on a
private network, which credentials must be set in `firmware/secrets.yaml`.
To switch to a different network, update `firmware/secrets.yaml` and provide Wi-Fi
credentials or use the ESPHome captive portal that will be available when the
device cannot connect to the configured network.

Format of `firmware/secrets.yaml`:
```yaml
wifi_ssid: "YourWiFiSSID"
wifi_password: "YourWiFiPassword"
```

## ROS 2 Node

The corresponding ROS 2 node for this sensor is `sen0337_node`. It polls the
ESPHome web server to retrieve distance measurements and publishes them as a
`sensor_msgs/Range` message.

- **Default IP:** `192.168.105.67`
- **ESPHome Endpoint:** `/sensor/distance`
- **Output Topic:** `/sen0337/distance` (Range in meters)
- **Frame ID:** `sen0337_link`

### Usage

Run the node (after building `ros_node/` inside your ROS 2 workspace with `colcon build`):
```bash
source <ROS Workspace>/install/setup.bash
ros2 run sen0337_driver sen0337_node --ros-args -p sensor_ip:=192.168.105.67
```

## Setup Instructions
1. (Recommended, not necessary) Connect the M5 Atom Lite to a PC and flash it with the factory firmware.
2. Go to `web.esphome.io` and connect to your desired Wi-Fi network. Check the device IP and modify `firmware/atomlite-distance.yaml` and `ros_node/sen0337_driver/sen0337_node.py` to reflect this.
3. Compile and flash the firmware using pixi (from the `firmware/` directory):
   ```bash
   pixi run compile
   pixi run upload --device {ip_address}
   ```
4. Verify that the device runs properly, either by checking the web server, endpoint, or ROS node (if something isn't working, debugging in this order is recommended).
