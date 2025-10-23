#include "metrics.hpp"

Metrics::Metrics() 
    : history_(Config::WINDOW_SIZE, false)
    , history_index_(0)
    , history_size_(0)
    , success_count_(0)
    , total_payments_(0) {
    logged_rates_.reserve(Config::NUM_PAYMENTS / Config::LOG_INTERVAL + 1);
}

void Metrics::record(bool success) {
    // Remove old value from success count if buffer is full
    if (history_size_ == Config::WINDOW_SIZE) {
        if (history_[history_index_]) {
            success_count_--;
        }
    } else {
        history_size_++;
    }
    
    // Add new value
    history_[history_index_] = success;
    if (success) {
        success_count_++;
    }
    
    // Move to next position in circular buffer
    history_index_ = (history_index_ + 1) % Config::WINDOW_SIZE;
    total_payments_++;
}

double Metrics::success_rate() const {
    if (history_size_ == 0) {
        return 0.0;
    }
    return static_cast<double>(success_count_) / static_cast<double>(history_size_);
}

void Metrics::log_success_rate(PaymentCount payment_index, double rate) {
    logged_rates_.emplace_back(payment_index, rate);
}