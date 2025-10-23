import config
from network import SmallNetwork
from typing import List, Tuple


def auto_fill(net: SmallNetwork, src) -> bool:
    """
    Off-chain "auto-fill" rebalance via a circular payment along the cycle:
    u2 -> u3 -> u5 -> u6 -> u4 -> u2

    Trigger condition: if any channel on the cycle has capacity <= AUTO_FILL_THRESHOLD.
    Applies one unit payment along the cycle path to redistribute funds.

    Returns True if a rebalance occurred (cycle payment succeeded), False otherwise.
    """
    # Define the cycle path
    cycle_path: List[str] = ['u2', 'u3', 'u4', 'u6', 'u5', 'u2']
    reversed_cycle_path: List[str] = ['u6', 'u4', 'u3', 'u2', 'u5', 'u6']
    threshold = config.AUTO_FILL_THRESHOLD

    # Check if any edge in the cycle is at or below threshold
    if net.capacity.get(('u2', 'u5'), 0) <= threshold or  net.capacity.get(('u5', 'u6'), 0) <= threshold:
            success = net.apply_payment(cycle_path)
            return success
    if net.capacity.get(('u5', 'u2'), 0) <= threshold or  net.capacity.get(('u6', 'u5'), 0) <= threshold:
            success = net.apply_payment(reversed_cycle_path)
            return success
    # for u, v in zip(cycle_path[:-1], cycle_path[1:]):
    #     if net.capacity.get((u, v), 0) <= threshold and src == 'u1':
    #         # Attempt the circular payment
    #         success = net.apply_payment(cycle_path)
    #         return success
    #     if net.capacity.get((u, v), 0) <= threshold and src == 'u7':
    #         # Attempt the circular payment
    #         success = net.apply_payment(reversed_cycle_path)
    #         return success
    return False
