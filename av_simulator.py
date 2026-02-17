import os
import json
import time
import glob
import folium
from datetime import datetime

class AVSimulator:
    def __init__(self, mission_id, log_dir="logs"):
        self.mission_id = mission_id
        self.log_dir = log_dir
        self.last_processed_file = None
        
        if not os.path.exists(log_dir):
            os.makedirs(log_dir)

    def get_latest_mission_json(self):
        """Finds the most recent JSON file for the specific mission."""
        pattern = os.path.join(self.log_dir, f"mission_{self.mission_id}_*.json")
        files = glob.glob(pattern)
        if not files:
            return None
        # Sort by file creation time/name to get the newest
        latest_file = max(files, key=os.path.getctime)
        if latest_file == self.last_processed_file:
            return None
        return latest_file

    def parse_and_visualize(self, file_path):
        """Processes the JSON and generates a simulation frame."""
        with open(file_path, 'r') as f:
            data = json.load(f)

        # 1. Initialize Map centered on vehicle
        car_pos = data['vehicle_state']['current_coords'] # [lat, lon]
        m = folium.Map(location=car_pos, zoom_start=18, tiles='CartoDB positron')

        # 2. Plot Candidate Routes (Selection Options)
        # We plot candidates in reverse order so Rank 1 is on top
        for route in sorted(data['candidate_routes'], key=lambda x: x['rank'], reverse=True):
            is_active = (route['rank'] == 1)
            color = "#2A80B9" if is_active else "#95A5A6" # Blue for active, Grey for alternatives
            weight = 6 if is_active else 3
            opacity = 0.9 if is_active else 0.4
            
            folium.PolyLine(
                route['path_coords'],
                color=color,
                weight=weight,
                opacity=opacity,
                tooltip=f"Rank {route['rank']}: {route['strategy']} (ETA: {route['eta_seconds']}s)"
            ).add_to(m)

        # 3. Plot Vehicle Marker
        folium.Marker(
            location=car_pos,
            icon=folium.Icon(color='blue', icon='car', prefix='fa'),
            popup=f"Mission: {self.mission_id}<br>Speed: {data['vehicle_state']['velocity']['vx']} m/s"
        ).add_to(m)

        # 4. Save Frame
        timestamp = datetime.now().strftime("%H%M%S")
        output_file = f"sim_frame_{self.mission_id}.html"
        m.save(output_file)
        self.last_processed_file = file_path
        print(f"[{timestamp}] New Route Applied. Frame updated: {output_file}")

    def run_simulation(self):
        print(f"Starting Simulation Loop for Mission: {self.mission_id}")
        print("Waiting for C++ engine output...")
        try:
            while True:
                latest = self.get_latest_mission_json()
                if latest:
                    self.parse_and_visualize(latest)
                time.sleep(1) # Poll every second
        except KeyboardInterrupt:
            print("\nSimulation stopped.")

if __name__ == "__main__":
    # Example Usage
    sim = AVSimulator(mission_id="ALPHA_01")
    sim.run_simulation()