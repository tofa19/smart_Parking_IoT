This is a solid IoT project. You've got entry/exit logic, ultrasonic occupancy detection, and OTA updates all baked in. To get this running on the **Blynk IoT** app (the current version), you need to mirror your code's logic in the Blynk Web Dashboard first.

Here is the documentation to get your ESP32 talking to the app.

---

## 1. Blynk Cloud Setup (Web Dashboard)

Before opening the mobile app, you must configure the "Template" on the [Blynk.cloud](https://blynk.cloud/) website.

### **Step A: Create a New Template**

1. Click **Templates** -> **+ New Template**.
2. **Name:** `Smart Parking System`
3. **Hardware:** `ESP32`
4. **Connection Type:** `WiFi`

### **Step B: Define Datastreams**

Go to the **Datastreams** tab and create the following five streams exactly as defined in your code:

| Name | Pin | Data Type | Min/Max | Description |
| --- | --- | --- | --- | --- |
| **Available Slots** | `V0` | Integer | 0 - 2 | Shows how many spots are left. |
| **Entry Gate** | `V1` | Integer | 0 - 1 | Button to manually open entry gate. |
| **Exit Gate** | `V2` | Integer | 0 - 1 | Button to manually open exit gate. |
| **Slot 1 Status** | `V5` | String | - | Displays "Available" or "Occupied". |
| **Slot 2 Status** | `V6` | String | - | Displays "Available" or "Occupied". |

### **Step C: Create Events (Notifications)**

Go to the **Events** tab. You **must** create these for `Blynk.logEvent()` to work:

1. **Event Code:** `vehicle_entry` | Type: Info
2. **Event Code:** `parking_full` | Type: Warning
3. **Event Code:** `vehicle_exit` | Type: Info

---

## 2. Hardware Wiring Diagram

Ensure your ESP32 is wired according to your code's GPIO definitions.

### **Wiring Summary**

* **IR Sensors:** Out pins to GPIO 2 (Entry) and GPIO 4 (Exit).
* **Servos:** Signal pins to GPIO 15 (Entry) and GPIO 13 (Exit). *Note: Use an external 5V power source for servos; the ESP32 3.3V pin usually isn't enough.*
* **Ultrasonic 1:** Trig -> GPIO 5, Echo -> GPIO 18.
* **Ultrasonic 2:** Trig -> GPIO 19, Echo -> GPIO 21.

---

## 3. Mobile App Configuration

1. Download the **Blynk IoT** app on iOS or Android.
2. Log in and find your "Smart Parking" project.
3. **Add Widgets:**
* **Value Display:** Set to `V0` (Title: "Total Free").
* **Button:** Set to `V1` (Mode: Switch, Title: "Entry Gate").
* **Button:** Set to `V2` (Mode: Switch, Title: "Exit Gate").
* **Labeled Value:** Set to `V5` (Title: "Slot 1").
* **Labeled Value:** Set to `V6` (Title: "Slot 2").



---

## 4. Code Implementation Notes

You have already provided the code, but remember:

* **Auth Token:** Ensure the `BLYNK_AUTH_TOKEN` in your code matches the one found in your Device Info tab on the web dashboard.
* **Libraries:** You need the `Blynk`, `ESP32Servo`, and `WiFi` libraries installed in your Arduino IDE.
* **Serial Monitor:** Keep your ESP32 connected to your PC initially. If the app says "Offline," check the Serial Monitor at **115200 baud** to see if it's hitting a WiFi connection error.

---

## 5. Using OTA (Over-The-Air)

Since you included `ArduinoOTA`:

1. Upload the code via USB the **first** time.
2. After that, as long as the ESP32 and your computer are on the **same WiFi**, the ESP32 will show up in your Arduino IDE under **Tools > Port** as "esp32-smart-parking".
3. You can now update the code wirelessly!

Would you like me to help you refine the logic for the "Parking Full" state to prevent the entry gate from opening even if the manual button is pressed?
