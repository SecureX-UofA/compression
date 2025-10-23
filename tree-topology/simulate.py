# simulate.py

import os
import csv
import matplotlib.pyplot as plt

from config import (
    C_VALUES,
    N_VALUES,
    TREE_TYPES,
    NUM_PAYMENTS,
    PAYMENT_SIZE,
    RANDOM_SEED,
    LOG_INTERVAL,
    RESULTS_DIR,
)
from tree_utils import make_line, make_binary_tree, make_star
from network import TreeNetwork
from payment_model import UnbiasedPaymentGen
from metrics import Metrics

# ensure output directory exists
os.makedirs(RESULTS_DIR, exist_ok=True)

# map tree_type to constructor
TREE_BUILDERS = {
    'line': make_line,
    'binary': make_binary_tree,
    'star': make_star,
}

# store results for CSV and plotting
records = []

for tree_type in TREE_TYPES:
    build = TREE_BUILDERS[tree_type]
    for n in N_VALUES:
        # build the undirected tree once per n
        G = build(n)
        for C in C_VALUES:
            # setup network, generator, metrics
            net = TreeNetwork(G, C)
            paygen = UnbiasedPaymentGen(
                nodes=list(G.nodes()),
                num_steps=NUM_PAYMENTS,
                seed=RANDOM_SEED
            )
            metrics = Metrics()

            # sum_path_len = 0
            delivered = 0

            # simulate until we deliver NUM_PAYMENTS off-chain successes
            while delivered < NUM_PAYMENTS:
                src, dst = next(iter(paygen))
                # For simplicity, just iterate fresh each time
                # Alternatively, you can pre-list payments:
                # payments = list(paygen); then index = delivered
                # src, dst = payments[delivered]

                # get the unique tree path and record its length
                path = net.find_path_streamlined(src, dst)
                
                
                # path_len = len(path) - 1
                # sum_path_len += path_len

                # try the payment
                if path:
                    
                    net.apply_payment(path)
                    reopen = False
                    for u, v in zip(path, path[1:]):
                        if net.capacity[(u, v)] == 0:
                            net.reopen_channel(u, v)
                            reopen = True

                    metrics.record(not reopen)
                    # delivered += 1
                else:
                    print("RIDI")
                    exit(0)
                    # failure: record on-chain reopen, reopen the drained channel, retry
                    # metrics.record(False)
                    # # find which hop drained
                    # p_test = net.unique_path(src, dst)

                    
                    
                    # immediately retry once (will succeed under active reopen)
                    # assert net.apply_payment(path), "Retry should succeed after reopen"
                    # metrics.record(True)
                delivered += 1

                # optional progress log
                if delivered % LOG_INTERVAL == 0:
                    print(f"{tree_type} n={n} C={C} delivered={delivered}")

            # finalize metrics and compute zeta
            measured_R = metrics.finalize()
            # zeta = sum_path_len / NUM_PAYMENTS
            # predicted_R = C**2 / zeta

            # record
            records.append({
                'tree_type': tree_type,
                'n': n,
                'C': C,
                # 'zeta': zeta,
                # 'predicted_R': predicted_R,
                'measured_R': measured_R
            })

# write CSV summary
csv_path = os.path.join(RESULTS_DIR, 'tree_scaling_results.csv')
with open(csv_path, 'w', newline='') as f:
    writer = csv.DictWriter(f, fieldnames=records[0].keys())
    writer.writeheader()
    writer.writerows(records)
print(f"Results written to {csv_path}")

# Plot: measured R vs predicted C^2/ζ for each tree_type (for the largest n)

# plot measured R vs theoretical C^2/ζ for each tree type and n
plt.figure(figsize=(8,6))
for tree_type in TREE_TYPES:
    # xs = [r for r in N_VALUES]
    for n in N_VALUES:
        # filter records for this config
        recs = [r for r in records if r['tree_type']==tree_type]
        total_c = C_VALUES[0] * 2
        ys = [total_c * total_c / r['measured_R'] for r in recs]
        print(N_VALUES, ys)
        print(records)
        plt.plot(N_VALUES, ys, marker='o', linestyle='-', label=f"{tree_type}, n={n}")

# plot the identity line y = x for reference
# # determine bounds
# all_theory = [r['predicted_R'] for r in records]
# min_x, max_x = min(all_theory), max(all_theory)
# plt.plot([min_x, max_x], [min_x, max_x], 'k--', label='Ideal $R=\\frac{C^2}{\\zeta}$')

plt.xlabel(r'Theoretical $R = \frac{C^2}{\zeta}$')
plt.ylabel(r'Measured Compression $R$')
plt.title('Tree‐Topology Scaling: Measured vs Theory')
plt.legend()
plt.grid(True)
plt.tight_layout()
plt.savefig(os.path.join(RESULTS_DIR, 'tree_scaling.png'))
plt.close()
