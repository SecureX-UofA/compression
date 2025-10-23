from typing import List, Dict
import config


def _build_neighbors(net) -> Dict[str, List[str]]:
    """
    Build a neighbor list mapping each node to its outgoing neighbors based on net.initial_capacity.
    """
    neighbors: Dict[str, List[str]] = {}
    for (u, v) in net.initial_capacity.keys():
        neighbors.setdefault(u, []).append(v)
    return neighbors


def _all_simple_paths(net, src: str, dst: str) -> List[List[str]]:
    """
    Compute all simple paths from src to dst in the small network via DFS.
    """
    neighbors = _build_neighbors(net)
    results: List[List[str]] = []

    def dfs(current: str, path: List[str]):
        if current == dst:
            results.append(path.copy())
            return
        for nxt in neighbors.get(current, []):
            if nxt not in path:
                path.append(nxt)
                dfs(nxt, path)
                path.pop()

    dfs(src, [src])
    return results


def spf_path(net, src, dst) -> List[str]:
    """
    Shortest-Path-First routing: pick the simple path with fewest hops.
    Returns the sequence of node labels from src to dst.
    """
    # src, dst = config.NODE_START, config.NODE_END
    paths = _all_simple_paths(net, src, dst)
    if not paths:
        return []
    # choose minimum-length path
    best = min(paths, key=len)
    return best


def lpf_path(net, src, dst) -> List[str]:
    """
    Longest-Path-First routing: pick the simple path with most hops.
    Returns the sequence of node labels from src to dst.
    """
    # src, dst = config.NODE_START, config.NODE_END
    paths = _all_simple_paths(net, src, dst)
    if not paths:
        return []
    # choose maximum-length path
    best = max(paths, key=len)
    return best
