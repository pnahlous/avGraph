#include <algorithm>
#include <chrono>
#include <iostream>
#include <fstream>
#include <map>
#include <nlohmann/json.hpp> // nlohmann/json librar
#include <queue>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

using json = nlohmann::json;
using namespace std;

// --- Data Structures ---
struct Node { string id; double lat, lon; };
struct Edge {
    string id;
    string from;
    string to;
    
    // Physical Attributes
    double length;       // meters
    double max_speed;    // m/s
    
    // Dynamic Attributes
    double congestion;   // multiplier (1.0 = free flow)
    double risk_factor;  // scalar (1.0 = nominal, >1.0 = hazardous)
    
    // Calculated Weight for Dijkstra/Yen's
    // Weight = (length / max_speed * congestion) * risk_factor
    double get_weight() const {
        return (length / max_speed * congestion) * risk_factor;
    }

    // Raw Travel Time (without risk penalty) for ETA reporting
    double get_travel_time() const {
        return (length / max_speed) * congestion;
    }
};
struct Path {
    vector<string> nodes;
    double total_weight = 0;
    bool operator>(const Path& other) const { return total_weight > other.total_weight; }
    bool operator==(const Path& other) const { return nodes == other.nodes; }
};

// --- Helper: Get Current Timestamp for Filename ---
string get_timestamp() {
    auto now = chrono::system_clock::now();
    auto in_time_t = chrono::system_clock::to_time_t(now);
    stringstream ss;
    ss << put_time(localtime(&in_time_t), "%Y%m%d_%H%M%S");
    return ss.str();
}

// --- Core Routing Class ---
class Router {
    map<string, Node> node_map;
    vector<Edge> all_edges;

    // Dijkstra that supports "ignored" nodes and edges for Yen's Algorithm
    Path dijkstra(string start, string target, const set<string>& ignored_edges, const set<string>& ignored_nodes) {
        map<string, double> dist;
        map<string, string> prev;
        for (auto const& [id, _] : node_map) dist[id] = 1e18;

        priority_queue<pair<double, string>, vector<pair<double, string>>, greater<pair<double, string>>> pq;
        dist[start] = 0;
        pq.push({0, start});
        cout << "[DEBUG] Starting Dijkstra from " << start << " to " << target << endl;
        cout << "[DEBUG] Total edges in memory: " << all_edges.size() << endl;
        if (!all_edges.empty()) {
            cout << "[DEBUG] Sample Edge 0: " << all_edges[0].from << " -> " << all_edges[0].to << endl;
        }
        while (!pq.empty()) {
            string u = pq.top().second;
            double d = pq.top().first;
            pq.pop();

            if (d > dist[u]) continue;
            if (ignored_nodes.count(u) && u != start) continue;
            if (u == target){ 
            cout << "[DEBUG] Target found! Path weight: " << d << endl;
                break;
            }

            bool found_neighbor = false;
            for (const auto& e : all_edges) {
                if (e.from == u) { // Found a potential path
                    found_neighbor = true;
                    if (ignored_edges.count(e.id) || ignored_nodes.count(e.to)) continue;

                    double weight = e.get_weight();
                    if (dist[u] + weight < dist[e.to]) {
                        dist[e.to] = dist[u] + weight;
                        prev[e.to] = u;
                        pq.push({dist[e.to], e.to});
                    }
                }
            }
            // If this triggers, your edge.from strings don't match your node IDs
            if (!found_neighbor && u == start) {
                cout << "[ERROR] No outgoing edges found for start node: " << u << endl;
            }
        }

        Path p;
        if (dist[target] == 1e18) return p;
        for (string v = target; v != ""; v = prev[v]) {
            p.nodes.push_back(v);
            if (v == start) break;
        }
        reverse(p.nodes.begin(), p.nodes.end());
        p.total_weight = dist[target];
        return p;
    }

public:
    void load_map(const json& j) {
        for (const auto& n : j["map_environment"]["nodes"]) 
            node_map[n["id"]] = {n["id"], n["location"]["lat"], n["location"]["lon"]};
        for (const auto& e : j["map_environment"]["edges"]) {
            double v = (double)e["v_max"];
            if (v <= 0) v = 1.0; // Prevent division by zero
            double w = ((double)e["len"] / v) * (double)e["cong"] * (double)e["risk"];
            all_edges.push_back({e["id"], e["start"], e["end"], (double)e["len"], v, (double)e["cong"], (double)e["risk"]});
            // double w = ((double)e["len"] / (double)e["v_max"]) * (double)e["cong"] * (double)e["risk"];
            // all_edges.push_back({e["id"], e["start"], e["end"], w});
            cout << "Loaded Edge: " << e["start"] << " to " << e["end"] << endl;

        }
        std::cout << " All Edges Size: " << all_edges.size() << std::endl;
    }

    vector<Path> find_k_paths(string start, string target, int k) {
        vector<Path> A; // Final K paths
        priority_queue<Path, vector<Path>, greater<Path>> B; // Candidate paths

        Path best = dijkstra(start, target, {}, {});
        if (best.nodes.empty()) return A;
        A.push_back(best);

        for (int i = 1; i < k; ++i) {
            for (int j = 0; j < (int)A[i-1].nodes.size() - 1; ++j) {
                string spur_node = A[i-1].nodes[j];
                vector<string> root_path_nodes(A[i-1].nodes.begin(), A[i-1].nodes.begin() + j + 1);

                set<string> ignored_edges;
                for (const auto& p : A) {
                    if (p.nodes.size() > (size_t)j && vector<string>(p.nodes.begin(), p.nodes.begin() + j + 1) == root_path_nodes) {
                        for (const auto& e : all_edges)
                            if (e.from == p.nodes[j] && e.to == p.nodes[j+1]) ignored_edges.insert(e.id);
                    }
                }

                set<string> ignored_nodes(root_path_nodes.begin(), root_path_nodes.end());
                ignored_nodes.erase(spur_node);

                Path spur_path = dijkstra(spur_node, target, ignored_edges, ignored_nodes);
                if (!spur_path.nodes.empty()) {
                    Path total_path;
                    total_path.nodes = root_path_nodes;
                    total_path.nodes.insert(total_path.nodes.end(), spur_path.nodes.begin() + 1, spur_path.nodes.end());
                    
                    // Recalculate weight
                    for (size_t n = 0; n < total_path.nodes.size()-1; ++n) {
                        for (const auto& e : all_edges)
                            if (e.from == total_path.nodes[n] && e.to == total_path.nodes[n+1]) total_path.total_weight += e.get_weight();
                    }
                    B.push(total_path); // In a real implementation, ensure uniqueness in B
                }
            }
            if (B.empty()) break;
            A.push_back(B.top());
            B.pop();
        }
        return A;
    }
// MISSION ORCHESTRATOR
    void compute_mission(string m_id, string start, string target, int k_count) {
        // 1. Execute Yen's Algorithm to get the top K paths
        vector<Path> paths = find_k_paths(start, target, k_count);
        
        json output;
        output["mission_metadata"] = {
            {"mission_id", m_id},
            {"timestamp", get_timestamp()}, // Uses the helper defined earlier
            {"candidate_count", paths.size()}
        };

        // Current state (Origin of this specific calculation step)
        output["vehicle_state"] = {
            {"current_node", start},
            {"current_coords", {node_map[start].lat, node_map[start].lon}},
            {"velocity", {{"vx", 11.5}, {"vy", 0.0}, {"vz", 0.0}}}
        };

        output["candidate_routes"] = json::array();

        // 2. Iterate through each path to extract detailed metrics
        for (size_t i = 0; i < paths.size(); ++i) {
            double total_travel_time = 0;
            double accumulated_risk = 0;
            vector<vector<double>> coords;

            // Traverse nodes in the path to calculate separate Time and Risk values
            for (size_t j = 0; j < paths[i].nodes.size(); ++j) {
                string current = paths[i].nodes[j];
                coords.push_back({node_map[current].lat, node_map[current].lon});

                if (j < paths[i].nodes.size() - 1) {
                    string next = paths[i].nodes[j+1];
                    
                    // Find the edge connecting current and next to get raw data
                    // Assuming edges are stored in a way that's easy to look up by nodes
                    for (const auto& e : all_edges) {
                        if (e.from == current && e.to == next) {
                            total_travel_time += e.get_travel_time();
                            accumulated_risk += e.risk_factor;
                            break;
                        }
                    }
                }
            }

            // 3. Construct the route object for this candidate
            json route;
            route["rank"] = i + 1;
            route["strategy"] = (i == 0) ? "Optimal (Balanced)" : "Alternative Route";
            route["path_nodes"] = paths[i].nodes;
            route["path_coords"] = coords;
            
            // These fields power the Python Side-by-Side Dashboard
            route["eta_seconds"] = total_travel_time;
            route["risk_index"] = (paths[i].nodes.size() > 1) ? 
                                accumulated_risk / (paths[i].nodes.size() - 1) : 1.0;
            route["total_weighted_cost"] = paths[i].total_weight;

            output["candidate_routes"].push_back(route);
        }

        // 4. Atomic Write to the "latest" file for the Python simulator to pick up
        string filename = "logs/mission_" + m_id + "_latest.json";
        ofstream o(filename);
        if (o.is_open()) {
            o << output.dump(4);
            o.close();
            cout << "[ROUTER] Mission " << m_id << " updated. Path Rank 1 ETA: " 
                << output["candidate_routes"][0]["eta_seconds"] << "s" << endl;
        }
    }
};
int main() {

    string mission_id = "ALPHA_01";
    string start_node = "N0";
    string target_node = "N9";
    int k_alternatives = 3;

    Router router;
    string current_node = start_node;

    cout << "--- Starting AV Simulation: " << mission_id << " ---" << endl;

    while (current_node != target_node) {
        // 1. Hot-reload the map (allows for real-time traffic/risk updates)
        ifstream i("input/neighbourhood_map.json");
        json map_data;
        i >> map_data;
        router.load_map(map_data);

        // 2. Compute the mission from the CURRENT location
        router.compute_mission(mission_id, current_node, target_node, k_alternatives);

        // 3. Find the next node to move to (from the optimal path)
        // We look at the latest generated JSON to see where to go next
        string log_file = "logs/mission_" + mission_id + "_latest.json";
        ifstream result_file(log_file);
        json latest_decision;
        result_file >> latest_decision;
        // CRITICAL FIX: Check if routes exist before accessing index [0]
        if (latest_decision["candidate_routes"].empty()) {
            cout << "FATAL: No paths found from " << current_node << " to " << target_node << endl;
            cout << "Check if N0 is connected to N9 in neighborhood_map.json." << endl;
            break; 
        }
        // The path[0] is current_node, path[1] is the next intersection
        vector<string> path = latest_decision["candidate_routes"][0]["path_nodes"];
        
        if (path.size() < 2) {
            cout << "ERROR: No path found to destination!" << endl;
            break;
        }

        string next_node = path[1];
        
        cout << "[SIM] Vehicle at " << current_node << ". Moving to " << next_node << "..." << endl;

        // 4. Simulate travel time (e.g., 3 seconds between intersections)
        // In a real project, this would be based on edge length and speed
        std::this_thread::sleep_for(std::chrono::seconds(10));

        // 5. Update state
        current_node = next_node;
    }

    cout << "--- Destination Reached: " << target_node << " ---" << endl;
    return 0;
}