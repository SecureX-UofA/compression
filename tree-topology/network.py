# network.py

"""
TreeNetwork wraps an undirected tree (networkx.Graph) into a directed-capacity model
with unit‐sized payments and active reopening on drained edges.
"""
from collections import deque
import networkx as nx

class TreeNetwork:
    def __init__(self, G: nx.Graph, C: int):
        """
        G: undirected tree with nodes labeled 0..n-1
        C: channel capacity (integer)
        """
        self.G = G
        self.C = C

        # Build initial directed capacities: for each undirected edge, two directed edges
        self.initial_capacity = {}
        for u, v in G.edges():
            self.initial_capacity[(u, v)] = C
            self.initial_capacity[(v, u)] = C

        # Current capacities (will be populated by reset)
        self.reset()

    def reset(self):
        """Restore all directed capacities to their initial values."""
        # shallow copy is fine since values are ints
        self.capacity = dict(self.initial_capacity)

    def unique_path(self, src: int, dst: int):
        """
        Return the unique simple path between src and dst in the tree,
        as a list of node IDs.
        """
        return nx.shortest_path(self.G, source=src, target=dst)

    def apply_payment(self, path: list) -> bool:
        """
        Attempt a unit‐sized payment along the given path (list of node IDs).
        Returns True on off‐chain success, False if any channel along the path is dry.
        On success, deducts 1 from each forward directed edge and credits 1 to reverse.
        """
        # Check feasibility
        for u, v in zip(path, path[1:]):
            if self.capacity.get((u, v), 0) < 1:
                return False

        # Apply balances
        for u, v in zip(path, path[1:]):
            self.capacity[(u, v)] -= 1
            self.capacity[(v, u)] += 1

        return True
    
    def find_path_streamlined(
        self,
        src_id: str,
        dst_id: str,
        # amount_msat: int = config.PAYMENT_AMOUNT_DOLLAR
    ):
        """
        Find a fewest-hop path from src to dst where every edge has
        at least amount_msat available capacity, using on-the-fly BFS.

        Returns a list of pubkeys in the path, or None if no path.
        """
        # Map pubkeys to IDs

        # BFS queue of (current_node, path_of_ids)
        queue = deque([(src_id, [src_id])])
        visited = {src_id}

        while queue:
            u, path = queue.popleft()
            if u == dst_id:
                # Convert IDs back to pubkeys
                return path

            # Explore neighbors using NetworKit iterator
            for v in self.G.neighbors(u):
                if v in visited:
                    continue
                # Check capacity
                if self.capacity.get((u, v), 0) < 1:
                    continue
                visited.add(v)
                queue.append((v, path + [v]))

        return None

    def reopen_channel(self, u: int, v: int):
        """
        Active reopening: reset only the drained directed edge (u->v)
        and its reverse (v->u) back to initial capacity.
        """
        cap = self.initial_capacity[(u, v)]
        self.capacity[(u, v)] = cap
        self.capacity[(v, u)] = cap
