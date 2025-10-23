#pragma once

#include "types.hpp"
#include <string>

namespace Config {
    // Path to the Lightning Network snapshot JSON file
    constexpr const char* TOPOLOGY_PATH = "2024-05-20.json";
    
    // Number of payments to simulate
    constexpr PaymentCount NUM_PAYMENTS = 500000000;
    
    // Payment model bias parameter ε (0 ≤ ε < 0.5)
    // The source is chosen from Group 1 with probability 0.5 + EPSILON when src and dst
    // are in different groups.
    constexpr double EPSILON = 0.1;
    
    // Channel capacity mode
    enum class CapacityMode {
        FIXED,  // Override all channels to FIXED_CAPACITY_DOLLAR
        REAL    // Use channel capacities from snapshot data
    };
    constexpr CapacityMode CAPACITY_MODE = CapacityMode::REAL;
    
    // If CAPACITY_MODE == FIXED, override all channels to this capacity
    constexpr CapacityMsat FIXED_CAPACITY_DOLLAR = 5;
    
    // Sliding window size for computing success rate (number of payments)
    constexpr PaymentCount WINDOW_SIZE = 10000;
    
    // Interval at which to log progress (every LOG_INTERVAL payments)
    constexpr PaymentCount LOG_INTERVAL = 10000;
    
    // Amount per payment
    constexpr PaymentAmount MIN_PAYMENT_AMOUNT_DOLLAR = 1;
    constexpr PaymentAmount MAX_PAYMENT_AMOUNT_DOLLAR = 1;
    
    // Random seed for reproducibility
    constexpr uint32_t RANDOM_SEED = 42;
    
    
    // Conversion factor from real capacity to our units
    constexpr CapacityMsat CAPACITY_CONVERSION_FACTOR = 1435;
    constexpr int CAPACITY_DIVISION_FACTOR = 2;

    constexpr int   REBALANCE_INTERVAL  = 10000;    // run every 100k payments
    constexpr int   MAX_CYCLE_LENGTH    = 5;        // only look at cycles ≤ 4 hops
}
