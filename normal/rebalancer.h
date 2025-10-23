#ifndef REBALANCER_H
#define REBALANCER_H

#include "network.hpp"
#include "config.hpp"
#include <vector>
#include <unordered_set>
#include <queue>
#include <random>

// Enhanced structure to represent channel preferences for LP model
struct ChannelPreference {
    NodeId from;
    NodeId to;
    CapacityMsat max_willing_to_lose;  // Δu,v > 0
    CapacityMsat max_willing_to_gain;  // |Δv,u| where Δv,u < 0
    CapacityMsat current_capacity;
    
    ChannelPreference(NodeId f, NodeId t, CapacityMsat lose, CapacityMsat gain, CapacityMsat cap)
        : from(f), to(t), max_willing_to_lose(lose), max_willing_to_gain(gain), current_capacity(cap) {}
};

// Structure to represent LP solution
struct LPSolution {
    struct PairHash {
        std::size_t operator()(const std::pair<NodeId, NodeId>& p) const {
            return std::hash<NodeId>()(p.first) ^ (std::hash<NodeId>()(p.second) << 1);
        }
    };
    std::unordered_map<std::pair<NodeId, NodeId>, CapacityMsat, PairHash> transfers;
    CapacityMsat total_flow;
};

class Rebalancer {
private:
    Network& network_;
    std::mt19937 rng_;
    
    // Structure to represent a depleted channel
    struct DepletedChannel {
        NodeId from;
        NodeId to;
        CapacityMsat original_capacity;
        
        DepletedChannel(NodeId f, NodeId t, CapacityMsat cap) 
            : from(f), to(t), original_capacity(cap) {}
    };
    
    // Structure to represent a rebalancing cycle
    struct RebalancingCycle {
        std::vector<NodeId> path;
        CapacityMsat rebalance_amount;
        
        RebalancingCycle(const std::vector<NodeId>& p, CapacityMsat amount)
            : path(p), rebalance_amount(amount) {}
    };

public:
    explicit Rebalancer(Network& network);
    
    // Main rebalancing function
    void rebalance();
    
private:
    // Core revive algorithm functions
    std::vector<DepletedChannel> find_depleted_channels();
    CapacityMsat calculate_rebalance_amount_original(const std::vector<NodeId>& path);
    CapacityMsat find_min_capacity_along_path(const std::vector<NodeId>& path);
    std::vector<RebalancingCycle> find_rebalancing_cycles(const std::vector<DepletedChannel>& depleted_channels);
    void execute_rebalancing_cycle(const RebalancingCycle& cycle);
    
    // Helper functions
    std::optional<std::vector<NodeId>> find_cycle_path(NodeId target_from, NodeId target_to, CapacityMsat min_amount);
    bool has_sufficient_capacity(const std::vector<NodeId>& path, CapacityMsat amount);
    CapacityMsat get_channel_capacity(NodeId from, NodeId to);
    CapacityMsat calculate_rebalance_amount(const std::vector<NodeId>& path);
    std::vector<ChannelPreference> collect_channel_preferences(const std::vector<NodeId>& cycle_nodes);
    LPSolution solve_linear_program(const std::vector<ChannelPreference>& preferences);
    // Statistics
    void print_rebalancing_stats(const std::vector<DepletedChannel>& depleted_before, 
                                const std::vector<RebalancingCycle>& cycles_executed);
};

#endif // REBALANCER_H