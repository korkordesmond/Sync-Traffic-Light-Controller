**Project:** Synchronous Traffic Light with Pedestrian Crossing
**Hardware:** ESP8266 (NodeMCU)
**Language:** C++ (Arduino)
**Target:** FPGA/ASIC Design Learning
**Date:** August 2026

---

## 1. Introduction

As part of my hardware design challenges, I sought a project to bridge the gap between microcontroller programming and digital logic synthesis. I chose to design a **"State Machine" Traffic Light Controller** that manages a 3-light intersection (Red, Yellow, Green) for two directions (North/South and East/West) using a strictly **synchronous design approach**.

The system includes a pedestrian button that allows users to request a crossing, triggering a priority interrupt that shortens the green cycle and initiates an "All-Red" safety phase.

### Why This Project?
This project was selected to simulate the core workflow of **ASIC and FPGA development**:
1.  **Finite State Machine (FSM) Design:** Moving away from sequential `if/else` code to discrete state transitions.
2.  **Synchronous Logic:** Replacing blocking `delay()` functions with non-blocking timers that mimic a hardware clock edge.
3.  **Priority Interrupts:** Implementing logic where an external input (pedestrian request) overrides the default timing sequence.
4.  **Hardware Abstraction:** Structuring C++ code so that the logic (`Next State`, `Output`) can be directly translated into Verilog or VHDL.

By building this on an ESP8266, I can validate the algorithm and timing logic on low-cost hardware before synthesizing the design into silicon or an FPGA.

---

## 2. System Architecture

### 2.1 State Definitions
The system operates as a **Moore Machine**, where outputs depend solely on the current state.

| State ID | Name | NS Light | WE Light | Pedestrian | Duration |
| :--- | :--- | :--- | :--- | :--- | :--- |
| 0 | `STATE_NS_GREEN` | 🟢 Green | 🔴 Red | ❌ Off | 5.0s (or 3.0s if requested) |
| 1 | `STATE_NS_YELLOW` | 🟡 Yellow | 🔴 Red | ❌ Off | 2.0s |
| 2 | `STATE_WE_GREEN` | 🔴 Red | 🟢 Green | ❌ Off | 5.0s (or 3.0s if requested) |
| 3 | `STATE_WE_YELLOW` | 🔴 Red | 🟡 Yellow | ❌ Off | 2.0s |
| 4 | `STATE_CROSSING` | 🔴 Red | 🔴 Red | ✅ Walk (7s) | 7.0s |

### 2.2 State Diagram
The logic flow ensures a safe transition sequence, with a "Priority Interrupt" path when a pedestrian request is detected.

```
                    no request
    ┌─────────────────────────────────┐
    │                                 │
    ▼                                 │
STATE_NS_GREEN ─────────────► STATE_NS_YELLOW ─────────────► STATE_WE_GREEN
    ▲                              │                            │
    │                              │ (request)                  │
    │                              ▼                            │
    │                         STATE_CROSSING                    │
    │                              ▲                            │
    │                              │ (request)                  │
    │                              │                            ▼
    └──────────────────────── STATE_WE_YELLOW ◄─────────────────┘
```

---

## 3. Hardware Implementation (ESP8266)

### 3.1 Pin Mapping
*Note: GPIO 15 (D8) is reserved for Flash on ESP8266. It must be LOW at boot. In this design, it is used carefully, but D0 (GPIO 16) is recommended for safety.*

| Component | Pin (ESP8266) | GPIO | Direction |
| :--- | :--- | :--- | :--- |
| **Pedestrian Request Button** | D5 | GPIO 14 | Input (Pull-Up) |
| **Pedestrian Walk LED** | D4 | GPIO 2 | Output |
| **WE Green LED** | D8 | GPIO 15 | Output (*Caution*) |
| **WE Yellow LED** | D7 | GPIO 13 | Output |
| **WE Red LED** | D6 | GPIO 12 | Output |
| **NS Green LED** | D2 | GPIO 4 | Output |
| **NS Yellow LED** | D1 | GPIO 5 | Output |
| **NS Red LED** | D0 | GPIO 16 | Output |

### 3.2 Circuit Logic
- **Button:** Connected between Pin and GND. Internal `INPUT_PULLUP` used.
- **LEDs:** Anode to Pin, Cathode to GND via 220Ω resistor.
- **Power:** 3.3V logic levels. Do not apply 5V to GPIO pins.

---

## 4. Software Implementation (C++)

The code is structured to mimic hardware blocks:
1.  **State Register:** `currentState` variable.
2.  **Combinational Logic:** `UpdateLight()` and `getNextState()` functions.
3.  **Clock/Timer:** `millis()` comparison logic.

### Key Code Snippet: Next State Logic
```cpp
TrafficState getNextState(TrafficState current, bool requested) {
  switch(current) {
    case STATE_NS_GREEN:
      lastGreenDirection = STATE_NS_GREEN;
      return requested ? STATE_CROSSING : STATE_NS_YELLOW;
    case STATE_NS_YELLOW:
      lastGreenDirection = STATE_WE_GREEN;
      return requested ? STATE_CROSSING : STATE_WE_GREEN;
    case STATE_WE_GREEN:
      lastGreenDirection = STATE_WE_GREEN;
      return requested ? STATE_CROSSING : STATE_WE_YELLOW;
    case STATE_WE_YELLOW:
      lastGreenDirection = STATE_NS_GREEN;
      return requested ? STATE_CROSSING : STATE_NS_GREEN;
    case STATE_CROSSING:
      return (lastGreenDirection == STATE_NS_GREEN) ? STATE_WE_GREEN : STATE_NS_GREEN;
    default:
      return STATE_NS_GREEN;
  }
}
```

### Key Code Snippet: Timing Logic (The "Clock")
```cpp
// Determine duration based on state
if (currentState == STATE_CROSSING) {
  currentDuration = crossDuration;
} else if (isCrossRequested && (currentState == STATE_NS_GREEN || currentState == STATE_WE_GREEN)) {
  currentDuration = greenDurationShort; // Priority Interrupt
} else if (currentState == STATE_NS_YELLOW || currentState == STATE_WE_YELLOW) {
  currentDuration = yellowDuration;
} else {
  currentDuration = greenDuration;
}

// Trigger state change if time elapsed
if ((currentTime - lastStateChangeTime) >= currentDuration) {
  // ... Update State ...
}
```

---

## 5. Mapping C++ to FPGA (Verilog/VHDL)

This section bridges the gap between software and hardware design.

| C++ Concept | FPGA Equivalent | Description |
| :--- | :--- | :--- |
| `enum TrafficState` | `reg [2:0] state_reg` | **State Register:** 3 Flip-Flops to store 5 states. |
| `currentState` variable | `current_state` | Holds the value of the Flip-Flops. |
| `getNextState()` | `always @(*)` block | **Combinational Logic:** Calculates `next_state` based on inputs. |
| `UpdateLight()` | `assign` or `always @(*)` | **Output Logic:** Drives LED pins based on `current_state`. |
| `millis()` counter | `counter` register | **Clock Divider:** Counts clock cycles to create time delays. |
| `if (time >= duration)` | `if (counter == max)` | **Comparator:** Checks if the timer has expired. |
| `isCrossRequested` | `reg request_latch` | **Input Synchronization:** Latches the button press. |
| `loop()` execution | `always @(posedge clk)` | **Synchronous Logic:** All state changes happen on the clock edge. |

### Verilog Translation Example
The C++ `getNextState` logic translates directly to a Verilog `case` statement:

```verilog
always @(*) begin
  case (current_state)
    STATE_NS_GREEN:
      next_state = (pedestrian_req) ? STATE_CROSSING : STATE_NS_YELLOW;
    STATE_NS_YELLOW:
      next_state = (pedestrian_req) ? STATE_CROSSING : STATE_WE_GREEN;
    // ... other states ...
    default:
      next_state = STATE_NS_GREEN;
  endcase
end
```

---

## 6. Testing & Debugging

### 6.1 Normal Operation
1.  System cycles: `NS Green` → `NS Yellow` → `WE Green` → `WE Yellow`.
2.  Verify LEDs match the state table.

### 6.2 Pedestrian Request
1.  Press button during `NS Green`.
2.  **Expected:** `NS Green` shortens to 3s → `NS Yellow` (2s) → `STATE_CROSSING` (All Red + Walk LED for 7s) → `WE Green`.
3.  **Check Serial Monitor:** Verify "Pedestrian Request Detected" and state transitions.

### 6.3 Common Issues
- **Boot Loop:** If the ESP8266 restarts continuously, **GPIO 15 (D8)** is likely HIGH at boot. Move the `WE_GreenLED` to **D0 (GPIO 16)** or **D1 (GPIO 5)**.
- **Button Not Detected:** Ensure the button is wired to GND and the pin uses `INPUT_PULLUP`. Check for 0.8V on the pin (indicates a short).
- **Stuck State:** Verify `lastStateChangeTime` is resetting correctly.

---

## 7. Conclusion

This project successfully demonstrates the **Finite State Machine** design pattern, a cornerstone of digital logic. By replacing `delay()` with a non-blocking timer and structuring code into distinct "Next State" and "Output" logic blocks, the C++ code becomes a direct prototype for an FPGA design.

**Next Steps:**
1.  Translate the `getNextState` logic into **Verilog**.
2.  Implement a **hardware debouncer** for the button.
3.  Synthesize the design on an **FPGA board**.
