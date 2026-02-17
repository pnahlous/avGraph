import streamlit as st
import json
import os
import pandas as pd
from streamlit_folium import st_folium
import folium
import time

# --- Page Configuration ---
st.set_page_config(page_title="AV Mission Control", layout="wide")

st.title("🚀 AV Autonomous Route Dashboard")

# --- Constants ---
LOG_FILE = "logs/mission_ALPHA_01_latest.json"

def load_latest_data():
    if os.path.exists(LOG_FILE):
        with open(LOG_FILE, 'r') as f:
            return json.load(f)
    return None

# --- Main Dashboard Loop ---
# This "placeholder" allows us to clear and redraw the UI every update
container = st.empty()

while True:
    data = load_latest_data()
    
    if data:
        with container.container():
            # 1. Create Layout: 2 Columns (Map on Left, Analytics on Right)
            col1, col2 = st.columns([3, 1])
            
            with col1:
                st.subheader(f"Live Map - Mission: {data['mission_metadata']['mission_id']}")
                
                # Center on vehicle
                car_pos = data['vehicle_state']['current_coords']
                m = folium.Map(location=car_pos, zoom_start=17, tiles='CartoDB Positron')
                
                # Draw Candidate Routes
                for route in data['candidate_routes']:
                    is_active = (route['rank'] == 1)
                    folium.PolyLine(
                        route['path_coords'],
                        color="#2980b9" if is_active else "#bdc3c7",
                        weight=6 if is_active else 3,
                        opacity=0.9 if is_active else 0.5,
                        tooltip=f"Rank {route['rank']}: {route['strategy']}"
                    ).add_to(m)
                
                # Add Car Marker
                folium.Marker(
                    location=car_pos,
                    icon=folium.Icon(color='blue', icon='car', prefix='fa')
                ).add_to(m)
                
                st_folium(m, width=900, height=600, key=f"map_{data['mission_metadata']['timestamp']}")

            with col2:
                st.subheader("📊 Path Analytics")
                
                # Create Comparison DataFrame for the table
                comparison_data = []
                for r in data['candidate_routes']:
                    comparison_data.append({
                        "Rank": r['rank'],
                        "Strategy": r['strategy'],
                        "ETA (s)": round(r['eta_seconds'], 2),
                        "Risk Index": round(r['risk_index'], 3)
                    })
                
                df = pd.DataFrame(comparison_data)
                st.table(df)
                
                # Metrics for the Active Route
                active = data['candidate_routes'][0]
                st.metric("Active ETA", f"{active['eta_seconds']:.1f}s")
                st.metric("Avg Risk", f"{active['risk_index']:.2f}")
                
                st.info(f"Last Updated: {data['mission_metadata']['timestamp']}")

    # Polling frequency
    time.sleep(1)