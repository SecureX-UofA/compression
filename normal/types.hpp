#pragma once

#include <cstdint>
#include <vector>
#include <string>

// Fast integer types instead of strings for performance
using NodeId = uint32_t;
using CapacityMsat = uint64_t;
using PaymentAmount = uint64_t;
using PaymentCount = uint64_t;

// Invalid node ID constant
constexpr NodeId INVALID_NODE_ID = UINT32_MAX;

// Edge representation for adjacency list
struct Edge {
    NodeId to;
    CapacityMsat capacity;
    
    Edge(NodeId destination, CapacityMsat cap) 
        : to(destination), capacity(cap) {}
};

// Payment request
struct PaymentRequest {
    NodeId src;
    NodeId dst;
    PaymentAmount amount;
    
    PaymentRequest(NodeId source, NodeId destination, PaymentAmount amt)
        : src(source), dst(destination), amount(amt) {}
};

// Path representation (sequence of node IDs)
using Path = std::vector<NodeId>;

// Success rate entry for output
struct SuccessRateEntry {
    PaymentCount payment_index;
    double success_rate;
    
    SuccessRateEntry(PaymentCount idx, double rate)
        : payment_index(idx), success_rate(rate) {}
};