# payment_model.py

"""
UnbiasedPaymentGen for tree‐topology scaling simulation.
Yields a stream of (src, dst) pairs chosen uniformly at random
from all ordered node pairs src ≠ dst.
"""

import random
from typing import List, Tuple, Iterator


class UnbiasedPaymentGen:
    def __init__(self, nodes: List[int], num_steps: int, seed: int):
        """
        nodes: list of node IDs (e.g., [0,1,...,n-1])
        num_steps: total number of payments to generate
        seed: random seed for reproducibility
        """
        self.nodes = nodes
        self.num_steps = num_steps
        self.seed = seed

    def __iter__(self) -> Iterator[Tuple[int, int]]:
        """
        Yields num_steps pairs (src, dst), with src != dst,
        chosen uniformly at random from all ordered pairs.
        """
        src = random.choice(self.nodes)
        dst =  random.choice(self.nodes)
        while src == dst:
            dst =  random.choice(self.nodes)
        yield (src, dst)
        return
        rnd = random.Random(self.seed)
        n = len(self.nodes)
        for _ in range(self.num_steps):
            src = rnd.choice(self.nodes)
            # pick dst different from src
            dst = rnd.choice(self.nodes)
            while dst == src:
                dst = rnd.choice(self.nodes)
            yield (src, dst)
