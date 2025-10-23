# tree_utils.py

"""
Factory functions to build tree topologies for the scaling simulation.
Each function returns a networkx.Graph with n nodes labeled 0..n-1.
"""

import networkx as nx


def make_line(n: int) -> nx.Graph:
    """
    Generate a path (line) graph on n nodes:
      0—1—2—…—(n-1)
    """
    G = nx.Graph()
    G.add_nodes_from(range(n))
    # connect i to i+1 for i in [0, n-2]
    G.add_edges_from((i, i + 1) for i in range(n - 1))
    return G


def make_binary_tree(n: int) -> nx.Graph:
    """
    Generate a binary‐heap‐style tree on n nodes:
      Node i has children at 2*i+1 and 2*i+2 (if those indices < n).
    This yields a balanced binary tree of size n.
    """
    G = nx.Graph()
    G.add_nodes_from(range(n))
    for i in range(n):
        left = 2 * i + 1
        right = 2 * i + 2
        if left < n:
            G.add_edge(i, left)
        if right < n:
            G.add_edge(i, right)
    return G


def make_star(n: int) -> nx.Graph:
    """
    Generate a star on n nodes:
      Center at 0, leaves at 1..n-1
    """
    if n < 1:
        raise ValueError("n must be at least 1")
    G = nx.Graph()
    G.add_nodes_from(range(n))
    # connect every leaf i>0 to center 0
    G.add_edges_from((0, i) for i in range(1, n))
    return G
