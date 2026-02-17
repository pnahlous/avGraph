# How the Python Simulation Flow Works

To visualize the re-calculation, your data flow should follow this 

sequence:
Step,Component,Action
1,Python,"Detects an obstacle or simply increments ""time"" and updates the mission request."
2,C++,"Reads the map, detects the obstacle, calculates K-Shortest Paths, and writes mission_ALPHA_01_143005.json."
3,Python,Notices the new file. Re-renders the map showing the Blue active route and Grey alternatives.
4,User,Opens sim_frame_ALPHA_01.html and sees the car moving and the routes changing dynamically.


# How the C++ Module works
To complete the loop, this C++ module acts as the "Navigation Brain." It reads your neighborhood map, performs the pathfinding math, and drops a timestamped JSON file that the Python simulator is already programmed to "watch."

I have used the nlohmann/json library here. This version implements a robust Dijkstra search and outputs the specific path_coords required for the Python visualization.



# How to run the full Simulation:
## Step 1(The Brain): Compile and run the C++ code.
g++ -std=c++17 -I "/opt/homebrew/include" router_engine.cpp -o router
./router
-- It will create a file like logs/mission_ALPHA_01_20260216_140500.json
## Step 2 (The Visualizer): Run the Python script.
source .venv/bin/activate
python av_simulator.py
-- It will see the new file, generate sim_frame_ALPHA_01.html, and wait for the next update.
## Step 3 (The Loop): * Change the congestion of a street in neighborhood_map.json
-- run the router module again
./router
-- The Python script will detect the new file, recalculate, and update the map frame.