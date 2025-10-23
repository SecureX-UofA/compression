# metrics.py

"""
Metrics for tree‐topology scaling simulation.
Tracks the total number of off‐chain successes and on‐chain reopenings,
and computes the final compression ratio.
"""
import config
class Metrics:
    def __init__(self):
        # Number of payments that went through off‐chain
        self.offchain_successes = 0
        # Number of on‐chain reopenings (failures)
        self.onchain_events = 0

    def record(self, success: bool):
        """
        Record the outcome of one payment attempt.
        :param success: True if the payment succeeded off‐chain; False if
                        it failed and caused an on‐chain reopen.
        """
        if success:
            self.offchain_successes += 1
        else:
            self.onchain_events += 1

    def finalize(self) -> float:
        """
        Compute the compression ratio R = (# off‐chain successes) /
                                         (# on‐chain reopenings).
        :return: compression ratio (float), or float('inf') if no failures occurred.
        """
        if self.onchain_events == 0:
            return float('inf')
        return config.NUM_PAYMENTS / self.onchain_events

    def summary(self) -> dict:
        """
        Return a summary of the run.
        """
        return {
            'offchain_successes': self.offchain_successes,
            'onchain_events': self.onchain_events,
            'compression_ratio': self.finalize()
        }
