# 2-DOF Quarter-Car Suspension: Arduino Firmware

This folder contains the two Arduino sketches used to run physical tests and stream sensor data over Serial for the 2-DOF quarter-car suspension rig. Both sketches log data at **200 Hz** (5 ms intervals) in CSV format, ready for the Python analysis pipeline.

## Folder Structure
The Arduino IDE requires each `.ino` file to sit inside a folder with the exact same name:

    Arduino_Files/
    ├── README.md
    ├── Pull_Down_Test_Code/
    │   └── Pull_Down_Test_Code.ino
    └── [Overall_test_to_csv]/
        └── [Overall_test_to_csv].ino

## Required Libraries
* **Pull-Down Test:** None (uses built-in Arduino functions only).
* **Frequency Sweep Test:** Requires the **PID** library (`PID_v1.h` by Brett Beauregard).
  * Install via **Arduino IDE -> Sketch -> Include Library -> Manage Libraries**, search for **PID by Brett Beauregard**, and install it.

## Hardware & Pin Connections
Both sketches assume 50 mm stroke linear potentiometers connected to a 10-bit Arduino ADC (`0-1023`), a Hall effect speed sensor, and a dual-PWM DC motor driver (e.g., BTS7960/IBT-2):

| Component | Arduino Pin | Notes |
| :--- | :--- | :--- |
| Wheel Plate Potentiometer | `A0` | Analog input (`0-50 mm`) |
| Chassis Plate Potentiometer | `A1` | Analog input (`0-50 mm`) |
| Road Plate Potentiometer | `A2` | Analog input (`0-50 mm`) |
| Hall Effect Sensor | `D2` | Hardware interrupt (`INPUT_PULLUP`, `FALLING` edge) |
| Motor Driver `RPWM` | `D9` | PWM speed control output (`0-255`) |
| Motor Driver `LPWM` | `D10` | Held `LOW` (unidirectional rotation) |

## Upload & Serial Settings
1. Open the desired `.ino` file in the **Arduino IDE**.
2. Select your board under **Tools -> Board** and the active USB port under **Tools -> Port**.
3. Click **Upload**.
4. Open **Tools -> Serial Monitor** (or a serial data logger such as CoolTerm or PuTTY) and set the baud rate to **`500000`**.

---

## 1. Free Decay Test (`Pull_Down_Test_Code.ino`)
Records free-decay chassis displacement from `A1` to calculate the baseline damping coefficient.

### How to Run
1. Upload the sketch and open the Serial Monitor at **`500000` baud** (opening the Serial Monitor resets the board and starts the countdown).
2. You have **5 seconds** to pull or push the chassis plate to a displaced position and hold it steady.
3. When the Serial Monitor prints `LEAVE IT! (Release now)`, let go of the chassis cleanly.
4. The Arduino records `Time_ms,Chassis_Position_mm` for **3 seconds** at 200 Hz, prints `TEST COMPLETE`, and halts.
5. **Saving the CSV:** Copy only from the `Time_ms,Chassis_Position_mm` header down to the last numerical row (exclude the countdown prompts and the `TEST COMPLETE` line) and save as `1.csv` through `10.csv` for the Python pull-down script.

---

## 2. Frequency Sweep Test (`[Overall_test_to_csv].ino`)
Drives the rotary exciter through a stepped sinusoidal frequency sweep using closed-loop PID speed control and logs all three plate positions alongside target and actual frequencies.

### Sweep & Control Parameters
* **Frequency Range:** `1.0 Hz` to `12.0 Hz` in `0.25 Hz` increments.
* **Step Hold Time:** `5 seconds` (`stepDuration = 5000` ms) per frequency step, with a smooth ramp filter (`+0.02 Hz` every `20 ms`) between steps to avoid sudden jerks.
* **PID Gains:** `Kp = 0.1`, `Ki = 0.4`, `Kd = 0.0` (computed in RPM).
* **Output Columns:** `Time_ms,Target_Hz,Actual_Hz,Wheel_Plate(A0),Chassis_Plate(A1),Road_Plate(A2)`

### How to Run
1. Power the motor driver and open the Serial Monitor or serial logger at **`500000` baud**.
2. After an initial **2-second delay**, the motor automatically ramps through each frequency step from `1.0 Hz` to `12.0 Hz`.
3. Once the final step finishes, the motor shuts off (`RPWM = 0`), prints `TEST_COMPLETE,0,0,0,0,0`, and halts.
4. **Saving the CSV:** Save the output starting at the header row and **delete the final `TEST_COMPLETE,0,0,0,0,0` row** before running the Python scripts (leaving text in the `Time_ms` column will cause a read error in `pandas`).

## Adapting for a Different Rig
If you are replicating this setup with different hardware, adjust these constants at the top of the sketches:
* `SENSOR_STROKE_MM`: Change `50.0` to match your linear potentiometers' stroke length in mm.
* `Kp`, `Ki`, `Kd`: Retune the PID gains in the sweep sketch if using a different motor or load.
* `maxTargetHz` and `stepDuration`: Adjust the upper frequency limit or settling time per step as needed.