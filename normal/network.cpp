#include "network.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>
#include <unordered_set>
using namespace std;
using json = nlohmann::json;

Network::Network() : next_node_id_(0) {}

void Network::load_snapshot(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file: " + path);
    }
    
    json data;
    file >> data;
    
    std::cout << "Loading network snapshot..." << std::endl;
    
    // First pass: collect all unique pubkeys and assign NodeIds
    std::unordered_set<std::string> unique_pubkeys;
    for (const auto& channel : data["edges"]) {
	if (channel["last_update"] == 0 || 
		blacklist.contains(channel["node1_pub"].get<std::string>()) || 
		blacklist.contains(channel["node2_pub"].get<std::string>())) {
		continue;
	}
        unique_pubkeys.insert(channel["node1_pub"].get<std::string>());
        unique_pubkeys.insert(channel["node2_pub"].get<std::string>());
    }
    
    // Create NodeId mappings
    for (const auto& pubkey : unique_pubkeys) {
	if (!blacklist.contains(pubkey))
        	get_or_create_node_id(pubkey);
    }
    
    // Initialize adjacency list
    adj_list_.resize(next_node_id_);
    
    std::cout << "Found " << next_node_id_ << " nodes" << std::endl;
    
    // Second pass: add edges
    size_t channel_count = 0;
    for (const auto& channel : data["edges"]) {
	if (channel["last_update"] == 0 || 
		blacklist.contains(channel["node1_pub"].get<std::string>()) || 
                blacklist.contains(channel["node2_pub"].get<std::string>())) {
                continue;
        }

        std::string src_pubkey = channel["node1_pub"].get<std::string>();
        std::string dst_pubkey = channel["node2_pub"].get<std::string>();
   	
        NodeId src_id = pubkey_to_id_[src_pubkey];
        NodeId dst_id = pubkey_to_id_[dst_pubkey];
        
        // Calculate capacity
        CapacityMsat capacity;
        if (Config::CAPACITY_MODE == Config::CapacityMode::FIXED) {
            capacity = Config::FIXED_CAPACITY_DOLLAR;
        } else {
            // Parse capacity from "amount_msat" field
            std::string amount_str = channel.value("capacity", "0msat");
            // Remove "msat" suffix if present
            if (amount_str.ends_with("msat")) {
                amount_str = amount_str.substr(0, amount_str.length() - 4);
            }
            CapacityMsat raw_capacity = std::stoull(amount_str);
            capacity = raw_capacity / Config::CAPACITY_DIVISION_FACTOR / Config::CAPACITY_CONVERSION_FACTOR;
        }
        
        // Add bidirectional edges
        add_edge(src_id, dst_id, capacity);
        add_edge(dst_id, src_id, capacity);
        
        channel_count++;
    }
     
    std::cout << "Loaded " << channel_count << " channels" << std::endl;
}

NodeId Network::get_or_create_node_id(const std::string& pubkey) {
    auto it = pubkey_to_id_.find(pubkey);
    if (it != pubkey_to_id_.end()) {
        return it->second;
    }
    
    NodeId new_id = next_node_id_++;
    pubkey_to_id_[pubkey] = new_id;
    id_to_pubkey_[new_id] = pubkey;
    all_nodes_.push_back(new_id);
    return new_id;
}

void Network::add_edge(NodeId from, NodeId to, CapacityMsat capacity) {
    // Find existing edge or create new one
    for (auto& edge : adj_list_[from]) {
        if (edge.to == to) {
            edge.capacity += capacity;
            return;
        }
    }
    // No existing edge found, create new one
    adj_list_[from].emplace_back(to, capacity);

    std::pair<NodeId, NodeId> edge_key = {from, to};
    original_capacities_[edge_key] = capacity;
}

void Network::reopen_channel(NodeId from, NodeId to) {
    std::pair<NodeId, NodeId> edge_key = {from, to};
    
    // Look up original capacity
    auto it = original_capacities_.find(edge_key);
    if (it == original_capacities_.end()) {
        std::cerr << "Warning: Original capacity not found for edge " 
                  << from << " -> " << to << std::endl;
        return;
    }
    
    CapacityMsat original_capacity = it->second;
    
    // Find the depleted edge and restore its original capacity
    for (auto& edge : adj_list_[from]) {
        if (edge.to == to && edge.capacity == 0) {
            edge.capacity = original_capacity;
            // std::cout << "Reopened channel from " << from << " to " << to 
            //           << " with original capacity " << original_capacity << std::endl;
            break;
        }
    }
}

std::optional<Path> Network::find_path(NodeId src, NodeId dst, PaymentAmount amount) {
    if (src == dst) {
        return std::nullopt;
    }
    return bfs_path(src, dst, amount);
}

std::optional<Path> Network::bfs_path(NodeId src, NodeId dst, PaymentAmount amount) {
    if (src >= adj_list_.size() || dst >= adj_list_.size()) {
        return std::nullopt;
    }
    
    // BFS with capacity constraint
    std::queue<NodeId> queue;
    std::vector<NodeId> parent(adj_list_.size(), INVALID_NODE_ID);
    std::vector<bool> visited(adj_list_.size(), false);
    
    queue.push(src);
    visited[src] = true;
    
    while (!queue.empty()) {
        NodeId current = queue.front();
        queue.pop();
        
        if (current == dst) {
            // Reconstruct path
            Path path;
            NodeId node = dst;
            while (node != INVALID_NODE_ID) {
                path.push_back(node);
                node = parent[node];
            }
            std::reverse(path.begin(), path.end());
            return path;
        }
        
        // Explore neighbors
        for (const auto& edge : adj_list_[current]) {
            NodeId neighbor = edge.to;
            if (!visited[neighbor] && edge.capacity >= amount) {
                visited[neighbor] = true;
                parent[neighbor] = current;
                queue.push(neighbor);
            }
        }
    }
    
    return std::nullopt; // No path found
}



// Alternative: Saturate channels in random directions
void Network::saturate_all_channels_random() {
    std::cout << "Saturating all channels in random directions..." << std::endl;
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 1);
    
    size_t total_channels_saturated = 0;
    std::set<std::pair<NodeId, NodeId>> processed_pairs;
    
    for (NodeId node_id = 0; node_id < adj_list_.size(); ++node_id) {
        for (const auto& edge : adj_list_[node_id]) {
            NodeId other_node = edge.to;
            
            std::pair<NodeId, NodeId> channel_pair = {std::min(node_id, other_node), std::max(node_id, other_node)};
            
            if (processed_pairs.find(channel_pair) != processed_pairs.end()) {
                continue;
            }
            processed_pairs.insert(channel_pair);
            
            auto* forward_edge = find_edge(node_id, other_node);
            auto* reverse_edge = find_edge(other_node, node_id);
            
            if (forward_edge && reverse_edge) {
                CapacityMsat total_capacity = forward_edge->capacity + reverse_edge->capacity;
                
                if (total_capacity > 0) {
                    // Randomly choose which direction gets full capacity
                    if (dis(gen) == 0) {
                        forward_edge->capacity = total_capacity;
                        reverse_edge->capacity = 0;
                    } else {
                        forward_edge->capacity = 0;
                        reverse_edge->capacity = total_capacity;
                    }
                    
                    total_channels_saturated++;
                }
            }
        }
    }
    
    std::cout << "Saturated " << total_channels_saturated << " channels in random directions" << std::endl;
}

// Helper function to find an edge between two nodes
Edge* Network::find_edge(NodeId from, NodeId to) {
    if (from >= adj_list_.size()) {
        return nullptr;
    }
    
    for (auto& edge : adj_list_[from]) {
        if (edge.to == to) {
            return &edge;
        }
    }
    return nullptr;
}

bool Network::apply_payment(const Path& path, PaymentAmount amount) {
    if (path.size() < 2) {
        return false;
    }
    
    // // First pass: check all capacities
    // for (size_t i = 0; i < path.size() - 1; ++i) {
    //     NodeId from = path[i];
    //     NodeId to = path[i + 1];
        
    //     bool found = false;
    //     for (const auto& edge : adj_list_[from]) {
    //         if (edge.to == to && edge.capacity >= amount) {
    //             found = true;
    //             break;
    //         }
    //     }
    //     if (!found) {
    //         return false;
    //     }
    // }
    
    // Second pass: apply payment
    bool is_reopened = true;
    for (size_t i = 0; i < path.size() - 1; ++i) {
        NodeId from = path[i];
        NodeId to = path[i + 1];

        bool channel_depleted = false;
        
        // Deduct capacity in forward direction
        for (auto& edge : adj_list_[from]) {
            if (edge.to == to) {
                edge.capacity -= amount;
                if (edge.capacity == 0) {
                    channel_depleted = true;
                }
                break;
            }
        }
        
        // Add capacity in reverse direction
        // bool found_reverse = false;
        for (auto& edge : adj_list_[to]) {
            if (edge.to == from) {
                edge.capacity += amount;
                // found_reverse = true;
                break;
            }
        }
        
        // If no reverse edge exists, create one
        // if (!found_reverse) {
        //     std::cout << "sLOOOOOOOOOOOR" <<std::endl;
        //     adj_list_[to].emplace_back(from, amount);
        // }
        if (channel_depleted) {
            is_reopened = false;
            reopen_channel(from, to);
        }
    }
    
    return is_reopened;
}

void Network::prune_network(double keep_fraction) {
    if (keep_fraction <= 0.0 || keep_fraction >= 1.0) {
        std::cout << "Keep fraction must be between 0 and 1" << std::endl;
        return;
    }
    
    size_t target_nodes = static_cast<size_t>(all_nodes_.size() * keep_fraction);
    if (target_nodes < 2) {
        std::cout << "Cannot prune to less than 2 nodes" << std::endl;
        return;
    }
    
    std::cout << "Pruning network from " << all_nodes_.size() 
              << " to " << target_nodes << " nodes..." << std::endl;
    
    // Step 1: Find nodes to keep using degree-based selection with connectivity preservation
    std::set<NodeId> nodes_to_keep = select_nodes_to_keep(target_nodes);
    
    // Step 2: Ensure connectivity by adding bridge nodes if necessary
    ensure_connectivity(nodes_to_keep, target_nodes);
    
    // Step 3: If we have too many nodes, randomly remove excess while maintaining connectivity
    if (nodes_to_keep.size() > target_nodes) {
        trim_to_exact_size(nodes_to_keep, target_nodes);
    }
    
    // Step 4: Remove nodes and edges not in the keep set
    remove_nodes_not_in_set(nodes_to_keep);
    
    std::cout << "Pruning complete. Network now has " << all_nodes_.size() << " nodes" << std::endl;
}


std::set<NodeId> Network::select_nodes_to_keep(size_t target_nodes) {
    // Pure random selection
    std::vector<NodeId> all_nodes_copy = all_nodes_;
    std::set<NodeId> selected;
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::shuffle(all_nodes_copy.begin(), all_nodes_copy.end(), gen);
    
    // Select first target_nodes randomly shuffled nodes
    for (size_t i = 0; i < std::min(target_nodes, all_nodes_copy.size()); ++i) {
        selected.insert(all_nodes_copy[i]);
    }
    
    return selected;
}

void Network::ensure_connectivity(std::set<NodeId>& nodes_to_keep, size_t target_nodes) {
    if (nodes_to_keep.empty()) return;
    
    // Iteratively connect components until we have one connected component
    int iteration = 0;
    while (iteration < 10) { // Prevent infinite loops
        iteration++;
        
        // Build subgraph adjacency for current nodes
        std::unordered_map<NodeId, std::vector<NodeId>> subgraph;
        for (NodeId node : nodes_to_keep) {
            for (const Edge& edge : adj_list_[node]) {
                if (nodes_to_keep.count(edge.to)) {
                    subgraph[node].push_back(edge.to);
                }
            }
        }
        
        // Find connected components
        std::vector<std::set<NodeId>> components = find_connected_components(subgraph, nodes_to_keep);
        
        if (components.size() <= 1) {
            std::cout << "Network is connected after " << iteration << " iteration(s)" << std::endl;
            return; // Already connected
        }
        
        std::cout << "Iteration " << iteration << ": Found " << components.size() 
                  << " disconnected components, adding bridge nodes..." << std::endl;
        
        // Sort components by size (largest first) to prioritize connecting bigger components
        std::sort(components.begin(), components.end(), 
                  [](const std::set<NodeId>& a, const std::set<NodeId>& b) {
                      return a.size() > b.size();
                  });
        
        // Connect all components to the largest one (component 0)
        bool added_bridges = false;
        for (size_t i = 1; i < components.size(); ++i) {
            // Find shortest path between largest component and component i
            NodeId src = *components[0].begin();
            NodeId dst = *components[i].begin();
            
            auto bridge_path = find_bridge_path(src, dst); // Don't avoid any nodes
            if (bridge_path) {
                // Add ALL nodes from the bridge path (excluding endpoints already in components)
                for (NodeId bridge_node : *bridge_path) {
                    if (nodes_to_keep.count(bridge_node) == 0) {
                        nodes_to_keep.insert(bridge_node);
                        added_bridges = true;
                        std::cout << "Added bridge node " << bridge_node << std::endl;
                    }
                }
            } else {
                std::cout << "Warning: Could not find bridge path between components" << std::endl;
            }
            
            // Stop if we've added too many nodes
            if (nodes_to_keep.size() >= target_nodes * 2) {
                std::cout << "Too many bridge nodes added, stopping connectivity enforcement" << std::endl;
                return;
            }
        }
        
        if (!added_bridges) {
            std::cout << "No more bridges could be added, stopping" << std::endl;
            break;
        }
    }
    
    std::cout << "Warning: Could not achieve full connectivity after " << iteration << " iterations" << std::endl;
}

std::vector<std::set<NodeId>> Network::find_connected_components(
    const std::unordered_map<NodeId, std::vector<NodeId>>& subgraph,
    const std::set<NodeId>& nodes) {
    
    std::vector<std::set<NodeId>> components;
    std::set<NodeId> unvisited = nodes;
    
    while (!unvisited.empty()) {
        std::set<NodeId> component;
        std::queue<NodeId> queue;
        
        NodeId start = *unvisited.begin();
        queue.push(start);
        component.insert(start);
        unvisited.erase(start);
        
        while (!queue.empty()) {
            NodeId current = queue.front();
            queue.pop();
            
            auto it = subgraph.find(current);
            if (it != subgraph.end()) {
                for (NodeId neighbor : it->second) {
                    if (unvisited.count(neighbor)) {
                        unvisited.erase(neighbor);
                        component.insert(neighbor);
                        queue.push(neighbor);
                    }
                }
            }
        }
        
        components.push_back(component);
    }
    
    return components;
}

std::optional<std::vector<NodeId>> Network::find_bridge_path(
    NodeId src, NodeId dst) {
    
    std::queue<NodeId> queue;
    std::unordered_map<NodeId, NodeId> parent;
    std::set<NodeId> visited;
    
    queue.push(src);
    visited.insert(src);
    parent[src] = INVALID_NODE_ID;
    
    while (!queue.empty()) {
        NodeId current = queue.front();
        queue.pop();
        
        if (current == dst) {
            // Reconstruct path
            std::vector<NodeId> path;
            NodeId node = dst;
            while (node != INVALID_NODE_ID) {
                path.push_back(node);
                node = parent[node];
            }
            std::reverse(path.begin(), path.end());
            return path;
        }
        
        for (const Edge& edge : adj_list_[current]) {
            NodeId neighbor = edge.to;
            if (!visited.count(neighbor)) {
                // Don't use avoid_nodes restriction - we want to find ANY path
                visited.insert(neighbor);
                parent[neighbor] = current;
                queue.push(neighbor);
            }
        }
    }
    
    return std::nullopt;
}

void Network::trim_to_exact_size(std::set<NodeId>& nodes_to_keep, size_t target_size) {
    if (nodes_to_keep.size() <= target_size) return;
    
    std::cout << "Trimming from " << nodes_to_keep.size() << " to " << target_size << " nodes..." << std::endl;
    
    size_t to_remove = nodes_to_keep.size() - target_size;
    std::vector<NodeId> candidates(nodes_to_keep.begin(), nodes_to_keep.end());
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::shuffle(candidates.begin(), candidates.end(), gen);
    
    // Try to remove nodes without breaking connectivity
    for (size_t i = 0; i < candidates.size() && to_remove > 0; ++i) {
        NodeId candidate = candidates[i];
        
        // Temporarily remove candidate and check if graph stays connected
        nodes_to_keep.erase(candidate);
        
        if (is_subgraph_connected(nodes_to_keep)) {
            to_remove--;
            std::cout << "Removed node " << candidate << ", " << to_remove << " more to remove" << std::endl;
        } else {
            // Put it back if removal breaks connectivity
            nodes_to_keep.insert(candidate);
        }
    }
    
    if (to_remove > 0) {
        std::cout << "Warning: Could not trim to exact size while maintaining connectivity. " 
                  << to_remove << " extra nodes remain." << std::endl;
    }
}

bool Network::is_subgraph_connected(const std::set<NodeId>& nodes) {
    if (nodes.empty()) return true;
    if (nodes.size() == 1) return true;
    
    // Build subgraph adjacency for selected nodes only
    std::unordered_map<NodeId, std::vector<NodeId>> subgraph;
    for (NodeId node : nodes) {
        for (const Edge& edge : adj_list_[node]) {
            if (nodes.count(edge.to)) {
                subgraph[node].push_back(edge.to);
            }
        }
    }
    
    // BFS from first node to see if we can reach all others
    std::set<NodeId> visited;
    std::queue<NodeId> queue;
    
    NodeId start = *nodes.begin();
    queue.push(start);
    visited.insert(start);
    
    while (!queue.empty()) {
        NodeId current = queue.front();
        queue.pop();
        
        auto it = subgraph.find(current);
        if (it != subgraph.end()) {
            for (NodeId neighbor : it->second) {
                if (visited.count(neighbor) == 0) {
                    visited.insert(neighbor);
                    queue.push(neighbor);
                }
            }
        }
    }
    
    // Connected if we visited all nodes
    return visited.size() == nodes.size();
}

void Network::remove_nodes_not_in_set(const std::set<NodeId>& nodes_to_keep) {
    // Create new mappings for kept nodes
    std::unordered_map<NodeId, NodeId> old_to_new_id;
    std::unordered_map<std::string, NodeId> new_pubkey_to_id;
    std::unordered_map<NodeId, std::string> new_id_to_pubkey;
    std::vector<NodeId> new_all_nodes;
    
    NodeId new_id = 0;
    for (NodeId old_id : nodes_to_keep) {
        old_to_new_id[old_id] = new_id;
        std::string pubkey = id_to_pubkey_[old_id];
        new_pubkey_to_id[pubkey] = new_id;
        new_id_to_pubkey[new_id] = pubkey;
        new_all_nodes.push_back(new_id);
        new_id++;
    }
    
    // Create new adjacency list
    std::vector<std::vector<Edge>> new_adj_list(nodes_to_keep.size());
    
    for (NodeId old_id : nodes_to_keep) {
        NodeId new_from = old_to_new_id[old_id];
        
        for (const Edge& edge : adj_list_[old_id]) {
            if (nodes_to_keep.count(edge.to)) {
                NodeId new_to = old_to_new_id[edge.to];
                new_adj_list[new_from].emplace_back(new_to, edge.capacity);
            }
        }
    }
    
    // Replace old data structures
    adj_list_ = std::move(new_adj_list);
    pubkey_to_id_ = std::move(new_pubkey_to_id);
    id_to_pubkey_ = std::move(new_id_to_pubkey);
    all_nodes_ = std::move(new_all_nodes);
    next_node_id_ = new_id;
}
