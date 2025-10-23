from typing import Dict


class Metrics:
    """
    Tracks payment outcomes and computes compression metrics.

    Methods:
      - record(success, reopened): log each payment's result
      - finalize(): return summary dict with compression rate and counts
    """

    def __init__(self):
        self.total_payments = 0
        self.on_chain_events = 0  # payments that hit chain (due to failure)
        self.rebalancing_events = 0  # off-chain auto-fill rebalances

    def record(self, success: bool, reopened) -> None:
        """
        Record a payment attempt.

        Args:
            success: True if payment succeeded off-chain, False if it failed (on-chain).
            reopened: True if an on-chain reopen occurred (active reopening),
                      or if an off-chain rebalance event was triggered.
        """

        self.total_payments += 1
        self.on_chain_events += reopened
        # if not success:
        #     self.on_chain_events += 1
        

    def finalize(self) -> Dict[str, float]:
        """
        Compute final metrics for the run.

        Returns:
            Dict with:
              - total_payments
              - on_chain_events
              - rebalancing_events
              - compression_rate (total_payments / on_chain_events)
        """
        compression = (
            float('inf') if self.on_chain_events == 0
            else self.total_payments / self.on_chain_events
        )
        return {
            'total_payments': self.total_payments,
            'on_chain_events': self.on_chain_events,
            'compression_rate': compression,
        }
