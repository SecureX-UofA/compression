import matplotlib.pyplot as plt
import config
from network import SmallNetwork
from routing import spf_path, lpf_path
from rebalancing import auto_fill
from payment_model import PaymentStream
from metrics import Metrics


def simulate_setting(C: int, routing_alg: str, rebalance_strat: str) -> dict:
    """
    Run the 7-node simulation for given C, routing algorithm, and rebalance strategy.
    Returns a dict of summary statistics.
    """
    net = SmallNetwork(C)
    net.reset()
    stream = PaymentStream(config.NUM_PAYMENTS, config.SEED)

    m = Metrics()
    
    for src, dst in stream:
        # Select path based on routing algorithm
        if routing_alg == 'SPF':
            if src == 'u1':
                path = ['u1', 'u2', 'u5', 'u6', 'u7']
            else:
                path = ['u7', 'u6', 'u5', 'u2', 'u1']
        else:
            if src == 'u1':
                path = ['u1', 'u2', 'u3', 'u4', 'u6', 'u7']
            else:
                path = ['u7', 'u6', 'u4', 'u3', 'u2', 'u1']

        # Attempt payment
        if rebalance_strat == 'auto_fill':
            auto_fill(net, src)

        reopened = 0
        success, saturated = net.apply_payment(path)

        if src == 'u1':
            if net.capacity.get(('u2', 'u5'), 0) == 0:
                net.reopen(('u2', 'u5'))
                reopened += 1
            if net.capacity.get(('u5', 'u6'), 0) == 0:
                net.reopen(('u5', 'u6'))
                reopened += 1
            if net.capacity.get(('u1', 'u2'), 0) == 0:
                net.reopen(('u1', 'u2'))
                reopened += 1
            if net.capacity.get(('u6', 'u7'), 0) == 0:
                net.reopen(('u6', 'u7'))
                reopened += 1

        if src == 'u7':
            if net.capacity.get(('u5', 'u2'), 0) == 0:
                net.reopen(('u5', 'u2'))
                reopened += 1
            if net.capacity.get(('u6', 'u5'), 0) == 0:
                net.reopen(('u6', 'u5'))
                reopened += 1
            if net.capacity.get(('u2', 'u1'), 0) == 0:
                net.reopen(('u2', 'u1'))
                reopened += 1
            if net.capacity.get(('u7', 'u6'), 0) == 0:
                net.reopen(('u7', 'u6'))
                reopened += 1

        if routing_alg == 'LPF':
            if net.capacity.get(('u2', 'u3'), 0) == 0:
                net.reopen(('u2', 'u3'))
                reopened += 1

            if net.capacity.get(('u3', 'u4'), 0) == 0:
                net.reopen(('u3', 'u4'))
                reopened += 1

            if net.capacity.get(('u4', 'u6'), 0) == 0:
                net.reopen(('u4', 'u6'))
                reopened += 1

            if net.capacity.get(('u3', 'u2'), 0) == 0:
                net.reopen(('u3', 'u2'))
                reopened += 1

            if net.capacity.get(('u4', 'u3'), 0) == 0:
                net.reopen(('u4', 'u3'))
                reopened += 1

            if net.capacity.get(('u6', 'u4'), 0) == 0:
                net.reopen(('u6', 'u4'))
                reopened += 1


        
        # print(src, saturated)

        # if not success:
        #     # Active reopening on failure
        #     for s in saturated:
        #         net.reopen(s)
        #     reopened += 1
    
            # Off-chain auto-fill rebalance if enabled
        

        m.record(success, reopened)

    stats = m.finalize()
    # Annotate with scenario parameters
    stats.update({'C': C, 'routing': routing_alg, 'rebalance': rebalance_strat})
    return stats

import os
import csv
def run():

    os.makedirs('results', exist_ok=True)
    results = []

    # for C in config.C_VALUES:
    #     for alg in config.ROUTING_ALGS:
    #         for reb in config.REBALANCING:
    #             if alg == 'LPF' and reb == 'auto_fill':
    #                 continue
    #             stats = simulate_setting(C, alg, reb)
    #             results.append(stats)
    #             print(f"C={C}, routing={alg}, rebalance={reb} -> compression={stats['compression_rate']:.2f}")

    # Extract X for plotting
    Cs = []
    for i in range(20, 101):
        Cs.append(i)
    Theo_LPF = [2/7 * C**2 for C in config.C_VALUES]
    Theo_SPF = [2/5 * C**2 for C in config.C_VALUES]
    Theo_AUTO = [6/7 * C**2 for C in config.C_VALUES]

    # Css = sorted(set(r['C'] for r in results))
    Css = config.C_VALUES
    # Theoretical curves
    # Theo_LPF = [2/7 * C**2 for C in Cs]
    # Theo_SPF = [2/5 * C**2 for C in Cs]
    # Theo_AUTO = [6/7 * C**2 for C in Cs]
    # Theo_AUTO = [2*(C**2)*(3*C-2)/(7*C-2) for C in Cs]
    print(Theo_LPF, Theo_SPF, Theo_AUTO)
    exit()

    # Simulation markers
    # sim_LPF   = [r['compression_rate'] for r in results if r['routing']=='LPF' and r['rebalance']=='none']
    # sim_SPF   = [r['compression_rate'] for r in results if r['routing']=='SPF' and r['rebalance']=='none']
    # sim_AUTO  = [r['compression_rate'] for r in results if r['routing']=='SPF' and r['rebalance']=='auto_fill']
#     C=20, routing=LPF, rebalance=none -> compression=113.93
# C=20, routing=SPF, rebalance=none -> compression=158.33
# C=20, routing=SPF, rebalance=auto_fill -> compression=334.47
# C=40, routing=LPF, rebalance=none -> compression=454.83
# C=40, routing=SPF, rebalance=none -> compression=646.83
# C=40, routing=SPF, rebalance=auto_fill -> compression=1359.06
# C=60, routing=LPF, rebalance=none -> compression=1077.12
# C=60, routing=SPF, rebalance=none -> compression=1448.44
# C=60, routing=SPF, rebalance=auto_fill -> compression=2967.36
# C=80, routing=LPF, rebalance=none -> compression=1821.16
# C=80, routing=SPF, rebalance=none -> compression=2437.84
# C=80, routing=SPF, rebalance=auto_fill -> compression=5649.72
# C=100, routing=LPF, rebalance=none -> compression=2790.96
# C=100, routing=SPF, rebalance=none -> compression=3946.33
# C=100, routing=SPF, rebalance=auto_fill -> compression=8680.56



#LONG RUN:
# C=20, routing=LPF, rebalance=none -> compression=114.55
# C=20, routing=SPF, rebalance=none -> compression=159.66
# C=20, routing=SPF, rebalance=auto_fill -> compression=333.66
# C=40, routing=LPF, rebalance=none -> compression=458.35
# C=40, routing=SPF, rebalance=none -> compression=638.78
# C=40, routing=SPF, rebalance=auto_fill -> compression=1344.74
# C=60, routing=LPF, rebalance=none -> compression=1026.99
# C=60, routing=SPF, rebalance=none -> compression=1439.76
# C=60, routing=SPF, rebalance=auto_fill -> compression=3050.64
# C=80, routing=LPF, rebalance=none -> compression=1858.18
# C=80, routing=SPF, rebalance=none -> compression=2568.58
# C=80, routing=SPF, rebalance=auto_fill -> compression=5257.62
# C=100, routing=LPF, rebalance=none -> compression=2838.17
# C=100, routing=SPF, rebalance=none -> compression=4071.00
# C=100, routing=SPF, rebalance=auto_fill -> compression=8641.55
#  sim_LPF = [114.55, 458.35, 1026.99, 1858.18, 2838.17]
#     sim_SPF = [159.66, 638.78, 1439.76, 2568.58, 4071.00]
#     sim_AUTO = [333.86, 1344.74, 3050.64, 5257.62, 8641.55]


# AVERAGE ON SEED
# C=20, routing=LPF, rebalance=none -> compression=114.22
# C=20, routing=SPF, rebalance=none -> compression=160.03
# C=20, routing=SPF, rebalance=auto_fill -> compression=339.03
# C=40, routing=LPF, rebalance=none -> compression=462.34
# C=40, routing=SPF, rebalance=none -> compression=647.50
# C=40, routing=SPF, rebalance=auto_fill -> compression=1374.76
# C=60, routing=LPF, rebalance=none -> compression=1030.08
# C=60, routing=SPF, rebalance=none -> compression=1443.42
# C=60, routing=SPF, rebalance=auto_fill -> compression=3101.74
# C=80, routing=LPF, rebalance=none -> compression=1859.77
# C=80, routing=SPF, rebalance=none -> compression=2604.17
# C=80, routing=SPF, rebalance=auto_fill -> compression=5592.84
# C=100, routing=LPF, rebalance=none -> compression=2844.14
# C=100, routing=SPF, rebalance=none -> compression=3980.89
# C=100, routing=SPF, rebalance=auto_fill -> compression=8756.57


    sim_LPF = [114.22, 462.34, 1030.08, 1859.77, 2844.14]
    sim_SPF = [160.03, 647.50, 1443.42, 2604.17, 3980.89]
    sim_AUTO = [339.03, 1374.76, 3101.74, 5592.84, 8756.57]

    plt.figure(figsize=(8,6))
    # Plot theoretical lines
    plt.plot(Cs, Theo_LPF, color='blue',   linestyle='-',  label=r'$\mathcal{R} = \frac{2}{7}\mathscr{C}^2$', linewidth=2.5)
    plt.plot(Cs, Theo_SPF, color='red',    linestyle='-',  label=r'$\mathcal{R} = \frac{2}{5}\mathscr{C}^2$', linewidth=2.5)
    plt.plot(Cs, Theo_AUTO,color='green',  linestyle='-',  label=r'$\mathcal{R} = \frac{6}{7}\mathscr{C}^2$', linewidth=2.5)
    # Overlay simulation points
    plt.scatter(Css, sim_LPF,   color='blue',  marker='o', s=50, label='LPF no rebalance', linewidth=2.5)
    plt.scatter(Css, sim_SPF,   color='red',   marker='x', s=50, label='SPF no rebalance', linewidth=2.5)
    plt.scatter(Css, sim_AUTO,  color='green', marker='s', s=50, label='SPF + auto-fill', linewidth=2.5)

    plt.xlabel('Capacity Multiplier $\mathscr{C}$', fontsize=16)
    plt.ylabel('Compression Rate', fontsize=16)
    plt.title('Impact of Routing & Rebalancing', fontsize=18)
    plt.grid(True, linestyle='--', alpha=0.5)
    plt.legend(fontsize=12)
    plt.tight_layout()
    plt.savefig('results/compression_vs_C__5050_avg.png')
    # plt.show()


if __name__ == '__main__':
    run()
