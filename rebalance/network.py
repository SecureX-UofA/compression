from typing import List, Dict, Tuple
import config


class SmallNetwork:
    """
    Represents the 7-node gadget topology from the paper's example:

          u1
           |
          u2
         /  \
       u3    u4
         \  /
          u5   (via u6)
           |
          u6
           |
          u7

    Channels (bidirectional) with capacities:
      - (u1,u2) and (u6,u7): 4*C units each direction
      - All other edges (u2-u3, u3-u5, u2-u4, u4-u6, u5-u6): 2*C units each direction
    """

    def __init__(self, C: int):
        self.C = C
        self.nodes = [f'u{i}' for i in range(1, 8)]

        # Define edges of the gadget (undirected)
        edges = [
            ('u1', 'u2'),
            ('u2', 'u3'), ('u3', 'u4'),
            ('u2', 'u5'), ('u5', 'u6'),
            ('u4', 'u6'),
            ('u6', 'u7'),
        ]

        # Initialize channel capacities
        self.initial_capacity: Dict[Tuple[str, str], int] = {}
        for u, v in edges:
            # Determine capacity multiplier
            if (u, v) in [('u1', 'u2'), ('u6', 'u7')] or (v, u) in [('u1', 'u2'), ('u6', 'u7')]:
                cap = 4 * C
            else:
                cap = 2 * C
            # Set both directions
            self.initial_capacity[(u, v)] = cap / 2
            self.initial_capacity[(v, u)] = cap / 2

        # Working copy for dynamic balances
        self.reset()

    def reset(self) -> None:
        """
        Reset live capacities to the initial configuration.
        """
        self.capacity = dict(self.initial_capacity)

    def apply_payment(self, path: List[str]) -> bool:
        """
        Attempt to apply a unit payment along the given node-path.

        Returns True if successful (all hops had capacity >=1), False otherwise.
        On success: deducts 1 from forward edges and credits 1 to reverse edges.
        """
        # Check feasibility
        l = []
        for u, v in zip(path[:-1], path[1:]):
            if self.capacity.get((u, v), 0) < 1:
                l.append((u,v))
        # Apply payment
        if len(l) != 0:
            return False, l
        for u, v in zip(path[:-1], path[1:]):
            self.capacity[(u, v)] -= 1
            self.capacity[(v, u)] = self.capacity.get((v, u), 0) + 1
        return True, None

    def reopen_all(self) -> None:
        """
        Active reopening: reset all channels to initial capacities.
        Called on any on-chain event (failed payment).
        """
        self.reset()
    
    def reopen(self, saturated) -> None:
        self.capacity[saturated] = self.initial_capacity[saturated]
        self.capacity[(saturated[1], saturated[0])] = self.initial_capacity[(saturated[1], saturated[0])]

    def get_balances(self) -> Dict[Tuple[str, str], int]:
        """
        Returns the current capacities for all directed edges.
        """
        return dict(self.capacity)
