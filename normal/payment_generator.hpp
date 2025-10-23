#pragma once

#include "types.hpp"
#include "config.hpp"
#include <vector>
#include <unordered_set>
#include <random>
#include <set>
#include <unordered_map>
#include <string>

class PaymentGenerator {
public:
    PaymentGenerator(const std::vector<NodeId>& all_nodes, double epsilon = Config::EPSILON);
    
    // Generate next payment request
    PaymentRequest next_payment();
    
private:
    std::vector<NodeId> nodes_;
    std::unordered_set<NodeId> group1_;
    std::unordered_set<NodeId> group2_;
    double epsilon_;
    
    // Fast random number generator
    std::mt19937 rng_;
    std::uniform_int_distribution<size_t> node_dist_;
    std::uniform_real_distribution<double> prob_dist_;
    
    // Helper functions
    bool is_in_group1(NodeId node) const { return group1_.count(node) > 0; }
    bool is_in_group2(NodeId node) const { return group2_.count(node) > 0; }
    void load_payment_pairs_from_csv(const std::unordered_map<std::string, NodeId>& pubkey_to_id);

    std::vector<std::pair<NodeId, NodeId>> payment_pairs_;
    size_t current_payment_index_;

};
