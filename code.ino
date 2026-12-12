#include <ESP8266WiFi.h>
#include <KiwisIoT.h>
#include <time.h>

// ---------- WIFI ----------
const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";

// ---------- KIWISIOT ----------
const char* topic = "YOUR_KIWISIOT_TOPIC_ID";

KiwisIoT kiwisiot(ssid, password, topic);

// ---------- HARDWARE ----------
#define BUZZER D5
#define RED_LED D6
#define GREEN_LED D7

// ---------- TIME (IST = UTC+5:30 = 19800s) ----------
const long GMT_OFFSET = 19800;
const int DAYLIGHT_OFFSET = 0;

// ---------- MEDICINE SETTINGS ----------
#define MAX_MEDICINES 8
#define MAX_TIMES 3

struct Medicine {
  String id;
  String name;
  String dosage;
  String times[MAX_TIMES];
  int timeCount;
  bool enabled;
  int lastFiredDay[MAX_TIMES];
};

Medicine medicines[MAX_MEDICINES];
int medicineCount = 0;

bool reminderActive = false;
int activeMedicine = -1;

unsigned long lastEventReset = 0;
bool eventNeedsReset = false;

// ---------- HELPERS ----------
String getField(String data, int index) {
  int start = 0;

  for (int i = 0; i < index; i++) {
    int pos = data.indexOf('|', start);
    if (pos < 0) return "";
    start = pos + 1;
  }

  int end = data.indexOf('|', start);
  if (end < 0) end = data.length();

  return data.substring(start, end);
}

// ---------- SAVE CLOUD SCHEDULE ----------
void updateMedicine(String data) {
  String id = getField(data, 0);
  String name = getField(data, 1);
  String dosage = getField(data, 2);
  String times = getField(data, 3);
  bool enabled = getField(data, 4).toInt() == 1;

  if (id.length() == 0) return;

  int index = -1;
  for (int i = 0; i < medicineCount; i++) {
    if (medicines[i].id == id) {
      index = i;
      break;
    }
  }

  if (index < 0) {
    if (medicineCount >= MAX_MEDICINES) return;
    index = medicineCount++;
  }

  medicines[index].id = id;
  medicines[index].name = name;
  medicines[index].dosage = dosage;
  medicines[index].enabled = enabled;
  medicines[index].timeCount = 0;

  int start = 0;
  while (start < times.length() && medicines[index].timeCount < MAX_TIMES) {
    int end = times.indexOf(',', start);
    if (end < 0) end = times.length();

    String t = times.substring(start, end);
    t.trim();

    int colon = t.indexOf(':');
    if (colon == 2 && t.length() == 5) {
      int h = t.substring(0, 2).toInt();
      int m = t.substring(3, 5).toInt();

      if (h >= 0 && h <= 23 && m >= 0 && m <= 59) {
        int slot = medicines[index].timeCount++;
        medicines[index].times[slot] = t;
        medicines[index].lastFiredDay[slot] = 0;
      }
    }
    start = end + 1;
  }

  Serial.println("Medicine schedule updated:");
  Serial.println(medicines[index].name);
}

// ---------- DOSE CONFIRMATION ----------
void confirmDose(String status) {
  if (activeMedicine < 0) return;

  digitalWrite(BUZZER, LOW);
  digitalWrite(RED_LED, LOW);
  digitalWrite(GREEN_LED, HIGH);

  reminderActive = false;

  // Channel 16: Dose status
  kiwisiot.send("16", status);
  Serial.println("Dose status: " + status);

  activeMedicine = -1;

  delay(1000);
  digitalWrite(GREEN_LED, LOW);
}

// ---------- CLOUD RECEIVE ----------
void cloudReceive(String channel, String value) {
  Serial.println("Cloud message received");
  Serial.println(channel + " : " + value);

  // Channel 10: Medicine schedule
  if (channel == "10") {
    updateMedicine(value);
  }

  // Channel 12: Patient response
  if (channel == "12") {
    if (value == "1" && reminderActive) {
      confirmDose("TAKEN");
    }
    if (value == "2" && reminderActive) {
      confirmDose("NOT_TAKEN");
    }
  }
}

// ---------- MEDICINE ALERT ----------
void triggerReminder(int index) {
  activeMedicine = index;
  reminderActive = true;

  digitalWrite(RED_LED, HIGH);
  digitalWrite(BUZZER, HIGH);

  Serial.println("MEDICINE REMINDER!");
  Serial.println(medicines[index].name);

  // Send medicine information
  kiwisiot.send("14", medicines[index].name);
  kiwisiot.send("15", medicines[index].dosage);

  // Channel 11: Trigger KiwisIoT event
  kiwisiot.send("11", 1);

  eventNeedsReset = true;
  lastEventReset = millis();
}

// ---------- NTP TIME ----------
bool getCurrentTime(struct tm &timeinfo) {
  time_t now = time(nullptr);
  if (now < 1700000000) return false;
  localtime_r(&now, &timeinfo);
  return true;
}

// ---------- CHECK MEDICINE TIME ----------
void checkMedicineSchedule() {
  struct tm timeinfo;
  if (!getCurrentTime(timeinfo)) return;

  char currentTime[6];
  snprintf(currentTime, sizeof(currentTime), "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);

  int today = (timeinfo.tm_year + 1900) * 1000 + timeinfo.tm_yday;

  for (int i = 0; i < medicineCount; i++) {
    if (!medicines[i].enabled) continue;

    for (int j = 0; j < medicines[i].timeCount; j++) {
      if (medicines[i].times[j] == String(currentTime) &&
          medicines[i].lastFiredDay[j] != today) {
        medicines[i].lastFiredDay[j] = today;
        triggerReminder(i);
      }
    }
  }
}

// ---------- SETUP ----------
void setup() {
  Serial.begin(115200);

  pinMode(BUZZER, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);

  digitalWrite(BUZZER, LOW);
  digitalWrite(RED_LED, LOW);
  digitalWrite(GREEN_LED, LOW);

  Serial.println("SMART MEDICINE REMINDER");

  // KiwisIoT initialization
  kiwisiot.onReceive(cloudReceive);
  kiwisiot.begin();

  // NTP initialization
  configTime(GMT_OFFSET, DAYLIGHT_OFFSET, "pool.ntp.org", "time.google.com");

  // Channel 13: Device online
  kiwisiot.send("13", 1);
  Serial.println("System initialized");
}

// ---------- MAIN LOOP ----------
void loop() {
  // Maintain KiwisIoT connection
  kiwisiot.run();

  // Reset event trigger after pulse
  if (eventNeedsReset && millis() - lastEventReset >= 1500) {
    kiwisiot.send("11", 0);
    eventNeedsReset = false;
  }

  // Check medicine schedule every second
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck >= 1000) {
    lastCheck = millis();
    checkMedicineSchedule();
  }

  delay(10);
}
