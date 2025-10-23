#include "payment_generator.hpp"
#include <algorithm>
#include <unordered_map>
#include <fstream>
#include <sstream>
#include <iostream>
#include <cstdlib> // For rand() and srand()
#include <ctime>   // For time()
#include <stdexcept>

PaymentGenerator::PaymentGenerator(const std::vector<NodeId>& all_nodes, double epsilon)
    : nodes_(all_nodes)
    , epsilon_(epsilon)
    , rng_(Config::RANDOM_SEED)
    , prob_dist_(0.0, 1.0)
    , current_payment_index_(0) {
    
    // Split nodes into two equal (or near-equal) groups
    std::vector<NodeId> shuffled_nodes = all_nodes;
    std::shuffle(shuffled_nodes.begin(), shuffled_nodes.end(), rng_);
    
    size_t mid = shuffled_nodes.size() / 2;
    
    // Reserve space for efficiency
    group1_.reserve(mid);
    group2_.reserve(shuffled_nodes.size() - mid);
    
    // Split into groups
    for (size_t i = 0; i < mid; ++i) {
        group1_.insert(shuffled_nodes[i]);
    }
    for (size_t i = mid; i < shuffled_nodes.size(); ++i) {
        group2_.insert(shuffled_nodes[i]);
    }

    // load_payment_pairs_from_csv(pubkey_to_id);
}

PaymentRequest PaymentGenerator::next_payment() {
    // Pick two distinct nodes uniformly at random
    // auto& pair = payment_pairs_[current_payment_index_];
    // NodeId u = pair.first;
    // NodeId v = pair.second;
    // current_payment_index_++;
    // std::cout << rng_ << std::endl;
    NodeId u, v;
    do {
        u = nodes_[node_dist_(rng_) % nodes_.size()];
        v = nodes_[node_dist_(rng_) % nodes_.size()];
    } while (u == v);

    bool u_in_g1 = is_in_group1(u);
    bool v_in_g1 = is_in_group1(v);
    bool u_in_g2 = is_in_group2(u);
    bool v_in_g2 = is_in_group2(v);
    
    NodeId src, dst;
    
    // Case 1: nodes in different groups --> biased direction
    if ((u_in_g1 && v_in_g2) || (u_in_g2 && v_in_g1)) {
        // Identify which is in group1 and which in group2
        NodeId node1, node2;
        if (u_in_g1 && v_in_g2) {
            node1 = u; // group1
            node2 = v; // group2
        } else {
            node1 = v; // group1
            node2 = u; // group2
        }
        
        // With probability 0.5 + epsilon, send from group1 to group2
        if (prob_dist_(rng_) < 0.5 + epsilon_) {
            src = node1;
            dst = node2;
        } else {
            src = node2;
            dst = node1;
        }
    } else {
        // Case 2: nodes in the same group --> fair coinflip for direction
        if (prob_dist_(rng_) < 0.5) {
            src = u;
            dst = v;
        } else {
            src = v;
            dst = u;
        }
    }

    int num = Config::MIN_PAYMENT_AMOUNT_DOLLAR + (rand() % Config::MAX_PAYMENT_AMOUNT_DOLLAR);
    return PaymentRequest(src, dst, num);
}



void PaymentGenerator::load_payment_pairs_from_csv(const std::unordered_map<std::string, NodeId>& pubkey_to_id) {
    std::ifstream file(Config::PAYMENT_CSV_FILE);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open payment CSV file");
    }
    
    std::string line;
    size_t line_number = 0;
    size_t skipped_lines = 0;
    while (line_number < Config::NUM_PAYMENTS) {
        std::getline(file, line);
    // while (std::getline(file, line)) {
        line_number++;
        
        // Skip empty lines
        if (line.empty()) {
            continue;
        }
        
        // Parse CSV line (source,destination)
        std::stringstream ss(line);
        std::string source_pubkey, dest_pubkey;
        
        if (!std::getline(ss, source_pubkey, ',') || !std::getline(ss, dest_pubkey)) {
            std::cerr << "Warning: Invalid CSV format at line " << line_number << ": " << line << std::endl;
            skipped_lines++;
            continue;
        }
        
        // Trim whitespace
        source_pubkey.erase(0, source_pubkey.find_first_not_of(" \t\r\n"));
        source_pubkey.erase(source_pubkey.find_last_not_of(" \t\r\n") + 1);
        dest_pubkey.erase(0, dest_pubkey.find_first_not_of(" \t\r\n"));
        dest_pubkey.erase(dest_pubkey.find_last_not_of(" \t\r\n") + 1);
        
        // Convert pubkeys to NodeIds
        auto src_it = pubkey_to_id.find(source_pubkey);
        auto dst_it = pubkey_to_id.find(dest_pubkey);
        
        if (src_it == pubkey_to_id.end()) {
            std::cerr << "Warning: Source pubkey not found in network at line " << line_number << ": " << source_pubkey << std::endl;
            skipped_lines++;
            continue;
        }
        
        if (dst_it == pubkey_to_id.end()) {
            std::cerr << "Warning: Destination pubkey not found in network at line " << line_number << ": " << dest_pubkey << std::endl;
            skipped_lines++;
            continue;
        }
        
        NodeId src_id = src_it->second;
        NodeId dst_id = dst_it->second;
        
        // Skip self-payments
        if (src_id == dst_id) {
            std::cerr << "Warning: Self-payment detected at line " << line_number << ", skipping" << std::endl;
            skipped_lines++;
            continue;
        }
        
        payment_pairs_.emplace_back(src_id, dst_id);
    }
    
    if (skipped_lines > 0) {
        std::cout << "Skipped " << skipped_lines << " invalid lines from CSV" << std::endl;
    }
    
    if (payment_pairs_.empty()) {
        throw std::runtime_error("No valid payment pairs found in CSV file");
    }
}
