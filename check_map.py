###
### Use this module to check the  neighbourhood_map.json file for reachability.
###
import json
import networkx as nx

def check_integrity(file_path):
    with open(file_path, 'r') as f:
        data = json.load(f)
    
    nodes = [n['id'] for n in data['map_environment']['nodes']]
    edges = data['map_environment']['edges']
    start_node = data['mission']['start_node']
    target_node = data['mission']['target_node']

    # 1. Initialize Directed Graph
    G = nx.DiGraph()
    G.add_nodes_from(nodes)
    
    for e in edges:
        # Check for ID typos
        if e['start'] not in nodes:
            print(f"❌ ERROR: Edge {e['id']} starts at non-existent node {e['start']}")
        if e['end'] not in nodes:
            print(f"❌ ERROR: Edge {e['id']} ends at non-existent node {e['end']}")
        
        G.add_edge(e['start'], e['end'], id=e['id'])

    print(f"--- Map Integrity Report: {data['system_metadata']['map_name']} ---")
    
    # 2. Check Global Connectivity
    is_reachable = nx.has_path(G, start_node, target_node)
    if is_reachable:
        path = nx.shortest_path(G, start_node, target_node)
        print(f"✅ SUCCESS: Path exists from {start_node} to {target_node}")
        print(f"   Shortest sequence: {' -> '.join(path)}")
    else:
        print(f"❌ FATAL: No physical path exists between {start_node} and {target_node}!")

    # 3. Check for Dead Ends (Sinks)
    sinks = [n for n, out_degree in G.out_degree() if out_degree == 0 and n != target_node]
    if sinks:
        print(f"⚠️  WARNING: Found 'Dead End' nodes (no exit): {sinks}")

    # 4. Check for Orphaned Nodes (Sources)
    sources = [n for n, in_degree in G.in_degree() if in_degree == 0 and n != start_node]
    if sources:
        print(f"⚠️  WARNING: Found 'Orphan' nodes (unreachable): {sources}")

    # 5. Coordinate Sanity Check
    for n in data['map_environment']['nodes']:
        lat, lon = n['location']['lat'], n['location']['lon']
        if not (30 < lat < 50) or not (-130 < lon < -60): # Basic North America bounds
            print(f"⚠️  POSSIBLE COORDINATE ERROR: Node {n['id']} is at ({lat}, {lon})")

if __name__ == "__main__":
    check_integrity('input/neighbourhood_map.json')