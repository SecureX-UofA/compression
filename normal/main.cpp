#include "network.hpp"
#include "payment_generator.hpp"
#include "metrics.hpp"
#include "config.hpp"
#include "rebalancer.h"
#include <iostream>
#include <fstream>
#include <chrono>
#include <iomanip>

void write_csv_results(const std::string& filename, const std::vector<SuccessRateEntry>& results) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot create CSV file " << filename << std::endl;
        return;
    }
    
    // Write header
    file << "payment_index,success_rate\n";
    
    // Write data
    for (const auto& entry : results) {
        file << entry.payment_index << "," << std::fixed << std::setprecision(6) 
             << entry.success_rate << "\n";
    }
    
    file.close();
    std::cout << "Results written to " << filename << std::endl;
}

int main(int argc, char* argv[]) {
    try {
        // Get setting name from command line
        std::string setting = "simulation";
        if (argc > 1) {
            setting = argv[1];
        }
        
        // auto start_time = std::chrono::high_resolution_clock::now();
        
        std::cout << "=== Lightning Network Payment Simulation ===" << std::endl;
        std::cout << "Setting: " << setting << std::endl;
        std::cout << "Payments: " << Config::NUM_PAYMENTS << std::endl;
        std::cout << "Epsilon: " << Config::EPSILON << std::endl;
        std::cout << "Window size: " << Config::WINDOW_SIZE << std::endl;
        std::cout << "Min Payment amount: " << Config::MIN_PAYMENT_AMOUNT_DOLLAR << std::endl;
        std::cout << "Max Payment amount: " << Config::MAX_PAYMENT_AMOUNT_DOLLAR << std::endl;
        std::cout << "Capacity mode: " << (Config::CAPACITY_MODE == Config::CapacityMode::FIXED ? "FIXED" : "REAL") << std::endl;
        if (Config::CAPACITY_MODE == Config::CapacityMode::FIXED) {
            std::cout << "Fixed capacity: " << Config::FIXED_CAPACITY_DOLLAR << std::endl;
        }
        std::cout << std::endl;
        
        // 1. Load network
        Network network;
        network.load_snapshot(Config::TOPOLOGY_PATH);
        network.saturate_all_channels_random();

        std::cout << "Network loaded successfully!" << std::endl;
        std::cout << "Total nodes: " << network.num_nodes() << std::endl << std::endl;
        
        // 2. Initialize components
        PaymentGenerator payment_gen(network.get_all_nodes(), Config::EPSILON);
        
        Metrics metrics;
        
        // 3. Main simulation loop
        std::cout << "Starting simulation..." << std::endl;
        PaymentCount successful_payments = 0;

        for (PaymentCount i = 1; i <= Config::NUM_PAYMENTS; ++i) {
            // Generate payment request
            PaymentRequest request = payment_gen.next_payment();
            // std::cout << request.src << " " << request.dst << std::endl;
            // Find path
            auto path = network.find_path(request.src, request.dst, request.amount);

            // Try to apply payment
            bool success = false;
            if (path.has_value()) {
                success = network.apply_payment(path.value(), request.amount);
            }
            
            if (success) {
                successful_payments++;
            }
            
            // Record result
            metrics.record(success);
            
            // Log progress
            if (i % Config::LOG_INTERVAL == 0 || i == Config::NUM_PAYMENTS) {
                double current_rate = metrics.success_rate();
                std::cout << "Payment " << i << ": success rate = " 
                          << std::fixed << std::setprecision(2) << (current_rate * 100.0) << "%" 
                          << " (window size: " << std::min(i, Config::WINDOW_SIZE) << ")" << std::endl;
                
                // Log this success rate
                metrics.log_success_rate(i, current_rate);
            }
        }
        
        // 4. Print final statistics
        std::cout << std::endl << "=== SIMULATION COMPLETE ===" << std::endl;
        std::cout << "Total payments: " << Config::NUM_PAYMENTS << std::endl;
        std::cout << "Successful payments: " << successful_payments << std::endl;
        std::cout << "Overall success rate: " 
                  << std::fixed << std::setprecision(2) 
                  << (100.0 * successful_payments / Config::NUM_PAYMENTS) << "%" << std::endl;
    
        
        // 5. Export results
        std::cout << std::endl << "Exporting results..." << std::endl;
        std::string csv_filename = setting + ".csv";
        write_csv_results(csv_filename, metrics.export_results());
        
        std::cout << std::endl << "Simulation completed successfully!" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
