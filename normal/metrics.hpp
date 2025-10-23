#pragma once

#include "types.hpp"
#include "config.hpp"
#include <vector>

class Metrics {
public:
    Metrics();
    
    // Record the result of a single payment attempt
    void record(bool success);
    
    // Compute success rate over the most recent window_size payments
    double success_rate() const;
    
    // Get total number of payments processed
    PaymentCount total_payments() const { return total_payments_; }
    
    // Export all recorded success rates
    const std::vector<SuccessRateEntry>& export_results() const { return logged_rates_; }
    
    // Add a success rate entry to the log (called during simulation)
    void log_success_rate(PaymentCount payment_index, double rate);

private:
    // Circular buffer for sliding window (much faster than deque)
    std::vector<bool> history_;
    size_t history_index_;
    size_t history_size_;
    size_t success_count_;
    
    // Logged success rates for export
    std::vector<SuccessRateEntry> logged_rates_;
    
    // Total payments processed
    PaymentCount total_payments_;
};