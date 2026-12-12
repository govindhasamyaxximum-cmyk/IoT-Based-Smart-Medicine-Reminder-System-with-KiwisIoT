# Smart Medicine Reminder System (NodeMCU + KiwisIoT)

Keeping track of multiple daily medications is easy to mess up—and hardcoded pill reminders get annoying the moment a prescription changes. This project is an IoT-based **Smart Medicine Reminder System** built with a **NodeMCU ESP8266** and **NTP internet time**, connected to [KiwisIoT](https://kiwisiot.in) for remote scheduling, live status tracking, and in-app notifications.

If you're looking for the full step-by-step build walkthrough and wiring notes, check out the [Hackster.io project blog](YOUR_HACKSTER_BLOG_LINK).

## How It Works

Instead of relying on the cloud to wake up the board at the exact second a dose is due, the NodeMCU caches the medicine schedules locally and checks them against NTP time every second:

* **Remote Scheduling:** Caregivers can add, update, or disable up to 8 medicines (with up to 3 reminder times each) directly from the [KiwisIoT](https://kiwisiot.in) dashboard without re-flashing the ESP8266.
* **Local Alerts:** When a dose is due, the buzzer sounds and the Red LED turns on. Even if Wi-Fi drops briefly, the cached schedule and synced clock keep local alerts working.
* **Cloud Notifications & Confirmation:** The NodeMCU triggers a KiwisIoT Logic & Events notification when a dose is due. Once the patient or caregiver confirms the dose (`TAKEN` or `NOT_TAKEN`) from the app, the buzzer turns off, the Green LED flashes, and the status updates on the dashboard.

## Hardware Connections

| Component | NodeMCU Pin | Purpose |
| :--- | :--- | :--- |
| **Buzzer (+)** | `D5` | Audible reminder alarm |
| **Red LED** (with 220Ω resistor) | `D6` | Active reminder indicator |
| **Green LED** (with 220Ω resistor) | `D7` | Dose confirmation flash |
| **All Grounds** | `GND` | Common ground |

## KiwisIoT Dashboard Setup

Create a panel named **`Smart_Medicine_Reminder`** on [kiwisiot.in](https://kiwisiot.in) and map the widgets to these channel IDs:

| Channel | Direction | Purpose |
| :--- | :--- | :--- |
| **10** | Cloud → Device | Push medicine schedule commands |
| **11** | Device → Cloud | Medicine due event trigger (`1` / `0`) |
| **12** | Cloud → Device | Patient response (`1` = Taken, `2` = Not Taken) |
| **13** | Device → Cloud | Device online status |
| **14** | Device → Cloud | Current medicine name |
| **15** | Device → Cloud | Dosage info |
| **16** | Device → Cloud | Dose confirmation status |

### Schedule Command Format (Channel 10)

Send pipe-separated strings to manage schedules on the fly:

```text
ID|Name|Dosage|HH:MM,HH:MM|Enabled(1/0)
```

* **Add / Update:** `MED001|Paracetamol|1 tablet|08:00,13:00,21:00|1`
* **Disable:** `MED001|Paracetamol|1 tablet|08:00,13:00,21:00|0`

To get phone alerts when a dose is due, add a **Logic & Events** rule (`MEDICINE_DUE_ALERT`) that sends an in-app notification whenever Channel `11` equals `1`.

## Getting Started (Arduino IDE)

1. Open `smart_medicine_reminder.ino` in the **Arduino IDE**.
2. Install the **ESP8266 Board Package** and select **NodeMCU 1.0 (ESP-12E Module)**.
3. Install the official [KiwisIoT Arduino Library](https://github.com/Kiwistron/KiwisIoT) from GitHub or the Arduino Library Manager.
4. Enter your Wi-Fi credentials and KiwisIoT Topic ID at the top of the sketch:
   ```cpp
   const char* ssid = "YOUR_WIFI_NAME";
   const char* password = "YOUR_WIFI_PASSWORD";
   const char* topic = "YOUR_KIWISIOT_TOPIC_ID";
   ```
5. Flash the board and open the Serial Monitor at `115200` baud to verify Wi-Fi, NTP sync, and cloud connection.

---

*Want to explore more ESP8266/ESP32 templates? Take a look at the [KiwisIoT Projects repository](https://github.com/Kiwistron/KiwisIoT-Projects). If you ever want to prototype or extend this same dashboard workflow on a PC or Raspberry Pi instead of a microcontroller, KiwisIoT also has an official [Python library (`kiwisiot`)](https://pypi.org/project/kiwisiot/) you can install via `pip install kiwisiot`.*