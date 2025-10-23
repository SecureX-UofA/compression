# config.py

"""
Configuration for the Tree‐Topology Scaling Simulation (Section III).
Keep it simple: we only need the final compression ratio.
"""

# Capacity multipliers to sweep over
C_VALUES = [100]

# Number of nodes in each tree
# For 'line' and 'star': n is total nodes; for 'binary', n should be the next power-of-two minus one
N_VALUES = [10,30,50,70,100]

# Types of trees to test
TREE_TYPES = ['line', 'binary', 'star']
# TREE_TYPES = ['line']

# Number of payments (off‐chain successes) to simulate per run
NUM_PAYMENTS = 10000000

# Size of each payment (unit‐sized)
PAYMENT_SIZE = 1

# Random seed for reproducibility
RANDOM_SEED = 42

# How often to print progress (every LOG_INTERVAL payments)
LOG_INTERVAL = 1000000

# Directory to write results (plots, CSVs)
RESULTS_DIR = "results"
