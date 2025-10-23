#include "rebalancer.h"
#include <iostream>
#include <algorithm>
#include <unordered_map>
#include <vector>
#include <limits>


Rebalancer::Rebalancer(Network& network) 
    : network_(network), rng_(Config::RANDOM_SEED + 1000) {
}

void Rebalancer::rebalance() {
    std::cout << "Starting revive rebalancing..." << std::endl;
    
    // Step 1: Find depleted channels
    auto depleted_channels = find_depleted_channels();
    std::cout << "Found " << depleted_channels.size() << " depleted channels" << std::endl;
    
    if (depleted_channels.empty()) {
        std::cout << "No depleted channels found, skipping rebalancing" << std::endl;
        return;
    }
    
    // Step 2: Find rebalancing cycles
    auto cycles = find_rebalancing_cycles(depleted_channels);
    std::cout << "Found " << cycles.size() << " rebalancing cycles" << std::endl;
    
    // Step 3: Execute rebalancing cycles
    for (const auto& cycle : cycles) {
        execute_rebalancing_cycle(cycle);
    }
    
    // Step 4: Print statistics
    print_rebalancing_stats(depleted_channels, cycles);
    
    std::cout << "Revive rebalancing completed" << std::endl;
}

std::vector<Rebalancer::DepletedChannel> Rebalancer::find_depleted_channels() {
    std::vector<DepletedChannel> depleted;
    
    // Iterate through all nodes and their edges
    for (NodeId node_id = 0; node_id < network_.num_nodes(); ++node_id) {
        const auto& edges = network_.get_edges(node_id);
        
        for (const auto& edge : edges) {
            // Consider a channel depleted if capacity is 0 or very low
            if (edge.capacity <= Config::PAYMENT_AMOUNT_DOLLAR / 10) {
                // Check if the reverse direction has significant capacity
                CapacityMsat reverse_capacity = get_channel_capacity(edge.to, node_id);
                if (reverse_capacity > Config::PAYMENT_AMOUNT_DOLLAR) {
                    depleted.emplace_back(node_id, edge.to, reverse_capacity);
                }
            }
        }
    }
    
    return depleted;
}

std::vector<Rebalancer::RebalancingCycle> Rebalancer::find_rebalancing_cycles(
    const std::vector<DepletedChannel>& depleted_channels) {
    
    std::vector<RebalancingCycle> cycles;
    
    // Try to find a rebalancing cycle for each depleted channel
    for (const auto& depleted : depleted_channels) {
        // Find a cycle that goes from depleted.to back to depleted.from
        // This will push liquidity in the opposite direction to revive the channel
        auto cycle_path = find_cycle_path(depleted.to, depleted.from, 
                                         Config::PAYMENT_AMOUNT_DOLLAR);
        
        if (cycle_path.has_value()) {
            CapacityMsat rebalance_amount = calculate_rebalance_amount(cycle_path.value());
            
            if (rebalance_amount > 0) {
                cycles.emplace_back(cycle_path.value(), rebalance_amount);
            }
        }
    }
    
    return cycles;
}

std::optional<std::vector<NodeId>> Rebalancer::find_cycle_path(NodeId target_from, NodeId target_to, 
                                                              CapacityMsat min_amount) {
    // Use BFS to find a path from target_from to target_to with sufficient capacity
    std::queue<NodeId> queue;
    std::vector<NodeId> parent(network_.num_nodes(), INVALID_NODE_ID);
    std::vector<bool> visited(network_.num_nodes(), false);
    
    queue.push(target_from);
    visited[target_from] = true;
    
    while (!queue.empty()) {
        NodeId current = queue.front();
        queue.pop();
        
        if (current == target_to) {
            // Reconstruct path
            std::vector<NodeId> path;
            NodeId node = target_to;
            while (node != INVALID_NODE_ID) {
                path.push_back(node);
                node = parent[node];
            }
            std::reverse(path.begin(), path.end());
            
            // Check if path has sufficient capacity
            if (has_sufficient_capacity(path, min_amount)) {
                return path;
            } else {
                break; // Path found but insufficient capacity
            }
        }
        
        // Explore neighbors
        const auto& edges = network_.get_edges(current);
        for (const auto& edge : edges) {
            NodeId neighbor = edge.to;
            if (!visited[neighbor] && edge.capacity >= min_amount) {
                visited[neighbor] = true;
                parent[neighbor] = current;
                queue.push(neighbor);
            }
        }
    }
    
    return std::nullopt;
}

bool Rebalancer::has_sufficient_capacity(const std::vector<NodeId>& path, CapacityMsat amount) {
    if (path.size() < 2) return false;
    
    for (size_t i = 0; i < path.size() - 1; ++i) {
        if (get_channel_capacity(path[i], path[i + 1]) < amount) {
            return false;
        }
    }
    return true;
}

CapacityMsat Rebalancer::get_channel_capacity(NodeId from, NodeId to) {
    const auto& edges = network_.get_edges(from);
    for (const auto& edge : edges) {
        if (edge.to == to) {
            return edge.capacity;
        }
    }
    return 0;
}

// Helper function to collect channel preferences for LP model
std::vector<ChannelPreference> Rebalancer::collect_channel_preferences(const std::vector<NodeId>& cycle_nodes) {
    std::vector<ChannelPreference> preferences;
    
    for (size_t i = 0; i < cycle_nodes.size(); ++i) {
        NodeId current = cycle_nodes[i];
        NodeId next = cycle_nodes[(i + 1) % cycle_nodes.size()];
        
        CapacityMsat forward_capacity = get_channel_capacity(current, next);
        CapacityMsat reverse_capacity = get_channel_capacity(next, current);
        
        // Calculate willingness based on current imbalance
        CapacityMsat total_channel_capacity = forward_capacity + reverse_capacity;
        CapacityMsat ideal_balance = total_channel_capacity / 2;
        
        // Node is willing to lose if it has excess capacity
        CapacityMsat willing_to_lose = 0;
        if (forward_capacity > ideal_balance) {
            willing_to_lose = forward_capacity - ideal_balance;
                                    ; // Don't drain completely
        }
        
        // Node is willing to gain if it's underbalanced
        CapacityMsat willing_to_gain = 0;
        if (forward_capacity < ideal_balance) {
            willing_to_gain = ideal_balance - forward_capacity;
                                    ; // Don't drain reverse completely
        }
        
        // Only add preference if there's mutual agreement on direction
        if (willing_to_lose > 0 && reverse_capacity > 0) {
            preferences.emplace_back(current, next, willing_to_lose, 
                                   std::min(willing_to_gain, reverse_capacity), 
                                   forward_capacity);
        }
    }
    
    return preferences;
}

// Simplified LP solver using greedy approach (for demonstration)
// In practice, you'd use a proper LP solver like GLPK, CPLEX, or implement simplex
LPSolution Rebalancer::solve_linear_program(const std::vector<ChannelPreference>& preferences) {
    LPSolution solution;
    solution.total_flow = 0;
    
    // Create flow balance constraints for each node
    std::unordered_map<NodeId, CapacityMsat> flow_balance;
    
    // Greedy approach: process preferences in order of potential benefit
    auto sorted_prefs = preferences;
    std::sort(sorted_prefs.begin(), sorted_prefs.end(), 
              [](const ChannelPreference& a, const ChannelPreference& b) {
                  return std::min(a.max_willing_to_lose, a.max_willing_to_gain) > 
                         std::min(b.max_willing_to_lose, b.max_willing_to_gain);
              });
    
    for (const auto& pref : sorted_prefs) {
        // Calculate maximum feasible transfer
        CapacityMsat max_transfer = std::min(pref.max_willing_to_lose, pref.max_willing_to_gain);
        
        // Check flow balance constraints
        CapacityMsat from_outflow = flow_balance[pref.from];
        CapacityMsat to_inflow = flow_balance[pref.to];
        
        // Adjust transfer to maintain balance constraints
        CapacityMsat feasible_transfer = max_transfer;
        
        // Simple balance check (in full LP, this would be more sophisticated)
        if (from_outflow + feasible_transfer > pref.current_capacity * 0.8) {
            feasible_transfer = std::max(0, (int)(pref.current_capacity * 0.8 - from_outflow));
        }
        
        if (feasible_transfer > 0) {
            solution.transfers[{pref.from, pref.to}] = feasible_transfer;
            solution.total_flow += feasible_transfer;
            
            // Update flow balance
            flow_balance[pref.from] += feasible_transfer;
            flow_balance[pref.to] -= feasible_transfer;
        }
    }
    
    return solution;
}

CapacityMsat Rebalancer::calculate_rebalance_amount(const std::vector<NodeId>& path) {
    if (path.size() < 2) return 0;
    
    // Step 1: Collect channel preferences along the path
    std::vector<ChannelPreference> preferences = collect_channel_preferences(path);
    
    if (preferences.empty()) {
        // Fallback to original method if no preferences found
        return calculate_rebalance_amount_original(path);
    }
    
    // Step 2: Solve the linear program
    LPSolution solution = solve_linear_program(preferences);
    
    // Step 3: Extract the rebalance amount for this specific path
    CapacityMsat total_path_flow = 0;
    for (size_t i = 0; i < path.size() - 1; ++i) {
        auto key = std::make_pair(path[i], path[i + 1]);
        if (solution.transfers.find(key) != solution.transfers.end()) {
            total_path_flow += solution.transfers[key];
        }
    }
    
    // Step 4: Apply safety constraints
    CapacityMsat min_capacity_along_path = find_min_capacity_along_path(path);
    CapacityMsat safe_amount = std::min(total_path_flow, min_capacity_along_path / 2);
    
    // Step 5: Cap to reasonable limits
    CapacityMsat max_rebalance = Config::PAYMENT_AMOUNT_DOLLAR * 10;
    CapacityMsat final_amount = std::min(safe_amount, max_rebalance);
    
    std::cout << "LP-based rebalance amount: " << final_amount 
              << " (total LP flow: " << solution.total_flow << ")" << std::endl;
    
    return final_amount;
}

// Original method as fallback
CapacityMsat Rebalancer::calculate_rebalance_amount_original(const std::vector<NodeId>& path) {
    if (path.size() < 2) return 0;
    
    CapacityMsat min_capacity = find_min_capacity_along_path(path);
    CapacityMsat rebalance_amount = min_capacity / 2;
    CapacityMsat max_rebalance = Config::PAYMENT_AMOUNT_DOLLAR * 10;
    
    return std::min(rebalance_amount, max_rebalance);
}

CapacityMsat Rebalancer::find_min_capacity_along_path(const std::vector<NodeId>& path) {
    CapacityMsat min_capacity = std::numeric_limits<CapacityMsat>::max();
    
    for (size_t i = 0; i < path.size() - 1; ++i) {
        CapacityMsat capacity = get_channel_capacity(path[i], path[i + 1]);
        min_capacity = std::min(min_capacity, capacity);
    }
    
    return min_capacity;
}
void Rebalancer::execute_rebalancing_cycle(const RebalancingCycle& cycle) {
    if (cycle.path.size() < 2) return;
    
    // Apply the rebalancing payment along the cycle
    // This is similar to applying a regular payment but for rebalancing
    for (size_t i = 0; i < cycle.path.size() - 1; ++i) {
        NodeId from = cycle.path[i];
        NodeId to = cycle.path[i + 1];
        
        // Deduct capacity in forward direction
        auto& from_edges = network_.get_mutable_edges(from);
        for (auto& edge : from_edges) {
            if (edge.to == to) {
                edge.capacity -= cycle.rebalance_amount;
                break;
            }
        }
        
        // Add capacity in reverse direction
        auto& to_edges = network_.get_mutable_edges(to);
        for (auto& edge : to_edges) {
            if (edge.to == from) {
                edge.capacity += cycle.rebalance_amount;
                break;
            }
        }
    }
}

void Rebalancer::print_rebalancing_stats(const std::vector<DepletedChannel>& depleted_before, 
                                        const std::vector<RebalancingCycle>& cycles_executed) {
    std::cout << "Rebalancing Statistics:" << std::endl;
    std::cout << "  Depleted channels before: " << depleted_before.size() << std::endl;
    std::cout << "  Cycles executed: " << cycles_executed.size() << std::endl;
    
    CapacityMsat total_rebalanced = 0;
    for (const auto& cycle : cycles_executed) {
        total_rebalanced += cycle.rebalance_amount;
    }
    std::cout << "  Total amount rebalanced: " << total_rebalanced << std::endl;
    
    // Check how many channels were revived
    auto depleted_after = find_depleted_channels();
    std::cout << "  Depleted channels after: " << depleted_after.size() << std::endl;
    
    if (depleted_after.size() < depleted_before.size()) {
        std::cout << "  Successfully revived " << (depleted_before.size() - depleted_after.size()) 
                  << " channels!" << std::endl;
    }
}