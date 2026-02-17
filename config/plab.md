This revised `plan.md` transitions your project into a full simulation environment. It establishes a **Decoupled Producer-Consumer Architecture** where the C++ engine acts as the "Brain" (producing path data) and Python acts as the "Body/World" (consuming data and simulating movement).

---

# 🚀 AV Simulation: Dynamic Route Selection Project Plan

## 1. Project Objective

To build a closed-loop simulation of an autonomous vehicle where a C++ engine dynamically recalculates routes based on changing conditions, and a Python visualizer orchestrates the "world" and vehicle movement.

---

## 2. System Architecture

The system operates as an **Asynchronous Pipeline**:

1. **Mission Trigger:** A specific Mission ID is initiated.
2. **C++ Routing Engine:** Consumes the global map and current mission state; outputs a **Timestamped JSON Artifact**.
3. **JSON File Store:** Serves as the communication bridge (Inter-Process Communication).
4. **Python Simulation Module:**
* Polls for the latest JSON for a specific Mission ID.
* Updates the vehicle's "GPS" position.
* Visualizes the current path and alternative "candidate" routes.
* Triggers re-calculations in C++ when a "World Event" (e.g., a new road closure) occurs.



---

## 3. C++ Module (The Router)

The engine is responsible for generating multiple path options, not just one.

* **Logic:** Implements a **k-Shortest Path algorithm** (e.g., Yen’s Algorithm) to generate top  paths.
* **Mission Handling:** Each execution is tagged with a `mission_id` to allow concurrent simulations.
* **Output Strategy:**
* Filename format: `logs/mission_{id}_{timestamp}.json`.
* Includes a `selection_priority` list, where paths are ranked by a weighted combination of time, safety, and energy.



---

## 4. Revised JSON Schema (Timestamped)

This schema now includes a list of candidate routes to support "Selection Options" in the UI.

```json
{
  "mission_metadata": {
    "mission_id": "ALPHA_01",
    "timestamp": "2026-02-16T14:30:05Z",
    "step_index": 12
  },
  "vehicle_state": {
    "current_node": "N4",
    "velocity": {"vx": 10.5, "vy": 0.0, "vz": 0.0}
  },
  "candidate_routes": [
    {
      "rank": 1,
      "strategy": "Fastest",
      "path": ["N4", "N5", "N9"],
      "eta_seconds": 310,
      "risk_index": 1.2
    },
    {
      "rank": 2,
      "strategy": "Safest (Avoids School Zone)",
      "path": ["N4", "N6", "N7", "N9"],
      "eta_seconds": 450,
      "risk_index": 0.8
    }
  ]
}

```

---

## 5. Python Module (Simulation & Visualization)

The Python script is no longer a static plotter; it is a **Playback and Logic Engine**.

* **Vehicle Movement:** Interpolates position between nodes over time to simulate a smooth 2D/3D move.
* **Selection UI:** Uses a sidebar (via `ipywidgets` or a simple console prompt) to allow the user to manually override the AV's choice and pick "Candidate #2."
* **Re-calculation Trigger:**
* **Time-based:** Every 30 seconds of simulated time.
* **Event-based:** If the vehicle detects a "Blockage" (simulated in Python), it signals the C++ module to regenerate the JSON.


* **Visuals (Folium/Leaflet):**
* **Blue line:** Currently active route.
* **Ghost/Dashed lines:** Alternative candidate routes.



---

## 6. Implementation Roadmap

### Phase 1: File-Based IPC

* [ ] Modify C++ to accept `mission_id` and `current_node` as CLI arguments.
* [ ] Implement C++ JSON writer using `<chrono>` for precise timestamping.

### Phase 2: Python Simulation Loop

* [ ] Build a `while vehicle_not_at_destination` loop in Python.
* [ ] Implement a "File Watcher" that detects when C++ has dropped a new JSON.
* [ ] Use `folium.plugins.TimestampedGeoJson` or a dynamic Leaflet map to show movement.

### Phase 3: Selection & Re-Routing

* [ ] Create a "Dynamic Obstacle" generator in Python.
* [ ] Add "Selection Options" overlay: visualize why the C++ engine ranked Path A over Path B.

---

### Next Step Recommendation

To get the simulation moving, would you like me to write the **Python Simulation Skeleton**? This script will "watch" a folder for new JSON files and move a marker on a map based on the coordinates inside those files.

For a deeper dive into how AVs make these sub-second decisions, this video covers the high-level architecture of motion planning and route selection.

[Autonomous Vehicle Path Planning Explained]()

This video is relevant because it explains how a vehicle transitions from a "Global Route" (your C++ logic) to "Local Planning" (the movement simulation you're building in Python).