"""
Configuration for the 7-node Routing & Rebalancing Simulation
"""

# List of channel capacity multipliers C to test
# (u1-u2 and u6-u7 channels have capacity 4*C; others 2*C)
C_VALUES = [20, 40, 60, 80, 100]

# Number of payments to simulate per experiment
NUM_PAYMENTS = 10000000

# Routing algorithms to evaluate
# 'LPF' = Longest-Path-First
# 'SPF' = Shortest-Path-First
# ROUTING_ALGS = ['LPF', 'SPF']
ROUTING_ALGS = ['LPF']

# Rebalancing strategies
# 'none'     = no rebalancing beyond active reopening
# 'auto_fill'= simple cycle-based refill on low-balance channels
REBALANCING = ['none', 'auto_fill']

# Random seed for reproducibility
SEED = 42

# Threshold for auto-fill rebalance trigger (when channel balance <= this value)
AUTO_FILL_THRESHOLD = 1

# Identifier labels for the two end nodes
NODE_START = 'u1'
NODE_END   = 'u7'
