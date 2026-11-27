# AI-Based Automated Cold Chain Box for Medicines and Vaccines

An ESP32-S3 based cold chain box that monitors temperature and humidity in real time and automatically regulates cooling to keep medicines and vaccines inside the safe **2 °C to 8 °C** range during storage and transport.

> Parts marked **TODO** need your own photos, details and measured results. Edit anything that differs from how you built the project.

## Features

- Real-time temperature and humidity monitoring with an SHT31 sensor
- Automatic cooling control with hysteresis (cooler on above 6 °C, off below 4 °C)
- Trend-based predictive control: if the box is warming quickly, cooling starts before the limit is crossed
- Alarm (LED and buzzer) when temperature leaves 2 to 8 °C or the sensor fails
- Fail-safe: on sensor failure the cooler is switched off and the alarm is raised, so contents are not frozen blindly
- CSV data logging and a plot of time spent inside the safe range

## How it works

```
 SHT31 (I2C) --> ESP32-S3 --> decide() --> cooler (Peltier via MOSFET) + fan
   temp, humidity    |
                     |--> alarm LED + buzzer   (outside 2-8 C or sensor fault)
                     '--> Serial CSV log  -->  tools/log_serial.py --> tools/plot_log.py
```

Every second the firmware reads the sensor and estimates the temperature trend (a least-squares slope over the last 30 samples, in °C per minute). It predicts the temperature 3 minutes ahead and switches cooling on early if that prediction crosses the cooling threshold. Minimum on/off times protect the cooler from rapid cycling.

### Control logic

| Condition | Action |
|-----------|--------|
| Temperature > 6 °C, or predicted > 6 °C | Cooling ON |
| Temperature < 4 °C, or predicted close to 2 °C | Cooling OFF |
| Temperature outside 2 to 8 °C | Alarm |
| Sensor not responding | Alarm, cooling OFF |

**TODO:** describe the AI / ML part exactly as you implemented it (model type, training data, accuracy). The trend-based prediction above is the default rule in `decide()`. Replace or extend it if your project uses a different model.

## Hardware

Assumed setup. **TODO:** edit to match your build.

| Part | Purpose |
|------|---------|
| ESP32-S3 | Controller |
| SHT31 | Temperature and humidity sensor (I2C) |
| Peltier module + heatsink | Cooling |
| MOSFET / relay module | Switches the cooler |
| Fan | Heatsink and air circulation |
| LED + active buzzer | Alarm |
| Insulated box, 12 V supply | Enclosure and power |

**TODO:** add a block diagram, circuit diagram and photos in `docs/`.

## Getting started

### 1. Firmware
1. Open `firmware/cold_chain_box/cold_chain_box.ino` in the Arduino IDE.
2. Install the ESP32 board package and the **Adafruit SHT31 Library**.
3. Edit the pin map and thresholds at the top of the file.
4. Select your ESP32-S3 board and upload.

### 2. Logging and plotting
```bash
pip install -r tools/requirements.txt
python tools/log_serial.py --port COM3 --out log.csv
python tools/plot_log.py log.csv
```
Use `/dev/ttyACM0` on Linux. The plot script reports min, max and mean temperature and the percentage of time spent inside 2 to 8 °C.

## Results

**TODO:** replace with your measured values.

| Metric | Result |
|--------|--------|
| Sensor accuracy vs. reference thermometer | TODO |
| Time inside 2 to 8 °C over a test run | TODO |
| Test duration | TODO |
| Time to cool from room temperature to 8 °C | TODO |

## Repository structure

```
ai-based-automated-cold-chain-box/
├── firmware/cold_chain_box/cold_chain_box.ino   Monitoring, control and alarm
├── tools/log_serial.py                          Save serial output to CSV
├── tools/plot_log.py                            Plot and safe-range report
├── tools/requirements.txt
└── README.md
```

## Future work

- Wi-Fi alerts (SMS, Telegram or email) and a cloud dashboard
- GPS location logging during transport
- Door-open detection and battery monitoring

## Author

Rudraksh Charde: [LinkedIn](https://www.linkedin.com/in/rudraksh-charde-9b150029b/) | [GitHub](https://github.com/Rudraksh-01)
