import json
import folium
from folium import Element
import os
import glob
import time

class AVDashboardSimulator:
    def __init__(self, mission_id, log_dir="logs"):
        self.mission_id = mission_id
        self.log_dir = log_dir
        self.last_file = None

    def create_comparison_table(self, routes):
        """Generates an HTML snippet for the side-by-side comparison."""
        rows = ""
        for r in routes:
            color = "blue" if r['rank'] == 1 else "gray"
            rows += f"""
            <tr style="color: {color};">
                <td>{r['rank']}</td>
                <td>{r['eta_seconds']:.1f}s</td>
                <td>{r.get('risk_index', 'N/A')}</td>
                <td>{r['strategy']}</td>
            </tr>
            """
        
        html = f"""
        <div style="position: fixed; bottom: 50px; left: 50px; width: 300px; height: 160px; 
                    background-color: white; border:2px solid grey; z-index:9999; font-size:14px;
                    padding: 10px; border-radius: 10px; opacity: 0.9;">
            <b>Mission Dashboard: {self.mission_id}</b><br>
            <table style="width:100%; text-align:left; border-collapse: collapse;">
                <thead>
                    <tr style="border-bottom: 1px solid #ddd;">
                        <th>Rank</th><th>ETA</th><th>Risk</th><th>Strategy</th>
                    </tr>
                </thead>
                <tbody>
                    {rows}
                </tbody>
            </table>
        </div>
        """
        return html

    def visualize(self, json_path):
        with open(json_path, 'r') as f:
            data = json.load(f)

        # Center map on vehicle current location
        car_pos = data['vehicle_state']['current_coords']
        m = folium.Map(location=car_pos, zoom_start=17, tiles='CartoDB Positron')

        # 1. Plot routes
        for route in sorted(data['candidate_routes'], key=lambda x: x['rank'], reverse=True):
            is_primary = (route['rank'] == 1)
            folium.PolyLine(
                route['path_coords'],
                color="#2980b9" if is_primary else "#95a5a6",
                weight=7 if is_primary else 3,
                opacity=0.8 if is_primary else 0.4,
                tooltip=f"Rank {route['rank']} Path"
            ).add_to(m)

        # 2. Add Vehicle Marker
        folium.Marker(
            location=car_pos,
            icon=folium.Icon(color='blue', icon='circle', prefix='fa'),
            popup="AV Current Position"
        ).add_to(m)

        # 3. Add the Side-by-Side Comparison Dashboard
        table_html = self.create_comparison_table(data['candidate_routes'])
        m.get_root().html.add_child(folium.Element(table_html))

        # 4. Save frame
        out_name = f"sim_viewer.html"
        m.save(out_name)
        print(f"Updated View: {out_name} | Position: {car_pos}")

    def run(self):
        print(f"Monitoring logs for mission: {self.mission_id}...")
        while True:
            pattern = os.path.join(self.log_dir, f"mission_{self.mission_id}_latest.json")
            files = glob.glob(pattern)
            if files:
                mtime = os.path.getmtime(files[0])
                if mtime != self.last_file:
                    self.visualize(files[0])
                    self.last_file = mtime
            time.sleep(1)

if __name__ == "__main__":
    sim = AVDashboardSimulator("ALPHA_01")
    sim.run()