import random
from typing import Iterator, Tuple
import config


class PaymentStream:
    """
    Generates an unbiased stream of payments between NODE_START and NODE_END.
    Each payment is a tuple (src, dst) with equal probability.
    """
    def __init__(self, num_payments: int, seed: int = config.SEED):
        self.num_payments = num_payments
        self.seed = seed
        self.rng = random.Random(seed)
        self.start = config.NODE_START
        self.end = config.NODE_END

    def __iter__(self) -> Iterator[Tuple[str, str]]:
        for _ in range(self.num_payments):
            if self.rng.random() < 0.5:
                yield (self.start, self.end)
            else:
                yield (self.end, self.start)
