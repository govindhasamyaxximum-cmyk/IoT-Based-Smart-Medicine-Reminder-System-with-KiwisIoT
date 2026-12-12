# IoT-Based Smart Medicine Reminder System

This project is a connected, multi-medicine reminder built with a **NodeMCU ESP8266**, **NTP internet time**, and **[KiwisIoT](https://kiwisiot.in)**. Instead of hardcoding pill schedules into the microcontroller, caregivers can push or update medicine timings remotely from the cloud, get notified when a dose is due, and track whether it was taken—all without re-flashing the board.

For the full build story, architecture breakdown, and step-by-step walkthrough, check out the [Hackster.io project blog](https://www.hackster.io/kggopi666/iot-based-smart-medicine-reminder-system-with-kiwisiot-60485e).

---

## How It Works

The NodeMCU syncs its clock over Wi-Fi using NTP (`Asia/Kolkata`) and listens for schedule updates pushed from your [KiwisIoT](https://kiwisiot.in) panel. Schedules are cached locally on the board so the buzzer and LEDs still fire on time even if the internet briefly drops.

When a scheduled minute hits:
1. The **Red LED** and **Buzzer** turn on locally.
2. The NodeMCU pushes the medicine name, dosage, and a due-alert trigger to KiwisIoT, firing an in-app notification via Logic & Events.
3. Once the patient or caregiver confirms the dose from the dashboard, the alarm stops, the **Green LED** flashes for a second, and the dose status (`TAKEN` or `NOT_TAKEN`) is logged back to the cloud.

---

## Hardware & Wiring

Connect the components to a **NodeMCU 1.0 (ESP-12E Module)**:

| Component | NodeMCU Pin | Notes |
| :--- | :--- | :--- |
| **Buzzer (+)** | `D5` | Audible reminder alarm |
| **Red LED** | `D6` | Active reminder indicator (use a 220Ω resistor) |
| **Green LED** | `D7` | Confirmation indicator (use a 220Ω resistor) |
| **Common Ground** | `GND` | Connects buzzer (-), Red LED cathode, and Green LED cathode |

---

## KiwisIoT Dashboard Setup

Create a panel named **`Smart_Medicine_Reminder`** on [kiwisiot.in](https://kiwisiot.in), grab your **Topic ID**, and map the following channels:

| Channel | Direction | Widget Type | Purpose |
| :--- | :--- | :--- | :--- |
| **10** | Cloud → Device | Text / Command Input | Push medicine schedule updates |
| **11** | Device → Cloud | Indicator | Medicine due trigger (`1` / `0`) |
| **12** | Cloud → Device | Command Input / Button | Patient response (`1` = Taken, `2` = Not Taken) |
| **13** | Device → Cloud | Indicator | Device online status |
| **14** | Device → Cloud | Display | Current medicine name |
| **15** | Device → Cloud | Display | Dosage information |
| **16** | Device → Cloud | Display | Dose status (`TAKEN` / `NOT_TAKEN`) |

### Schedule Command Format (Channel 10)
Send pipe-separated commands to add, update, or disable medicines (supports up to 8 medicines with 3 times each):

```text
ID|Name|Dosage|HH:MM,HH:MM|Enabled(1/0)
```

* **Add / Update:** `MED001|Paracetamol|1 tablet|08:00,13:00,21:00|1`
* **Disable:** `MED001|Paracetamol|1 tablet|08:00,13:00,21:00|0`

### Notification Rule (Logic & Events)
* **Rule Name:** `MEDICINE_DUE_ALERT`
* **Condition:** Channel `11` equals `1`
* **Action:** Send In-App Notification (*"Medicine reminder: Your scheduled medicine is due. Please check your medicine schedule."*)

---

## Getting Started (Arduino IDE)

1. Install the **ESP8266 Board Package** in Arduino IDE and select **NodeMCU 1.0 (ESP-12E Module)**.
2. Install the [KiwisIoT Arduino Library](https://github.com/Kiwistron/KiwisIoT) via Library Manager or by downloading it from GitHub.
3. Open `smart_medicine_reminder.ino` and fill in your Wi-Fi and KiwisIoT credentials:
   ```cpp
   const char* ssid = "YOUR_WIFI_NAME";
   const char* password = "YOUR_WIFI_PASSWORD";
   const char* topic = "YOUR_KIWISIOT_TOPIC_ID";
   ```
4. Upload the sketch and open the Serial Monitor at `115200` baud to verify Wi-Fi, NTP sync, and cloud messages.

If you're looking for more ESP8266/ESP32 templates to build on top of this, the [KiwisIoT Projects repository](https://github.com/Kiwistron/KiwisIoT-Projects) has plenty of working examples. And if you ever want to port this same workflow to a Raspberry Pi or test dashboard channels directly from a laptop, KiwisIoT also has a [Python library](https://pypi.org/project/kiwisiot/) (`pip install kiwisiot`) that works with the exact same channel setup.
