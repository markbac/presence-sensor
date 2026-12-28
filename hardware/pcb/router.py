"""A small two-layer maze router on a 0.2 mm grid.

Pads and holes are never crossed. Another net's track may be crossed at a price: that net is then taken
up and laid again, and the price of crossing it rises each time, so the search settles.
"""
import heapq

import numpy as np

STEP = 0.2
TURN, LAYER_CHANGE = 2, 40


class Grid:
    def __init__(self, width, height):
        self.w, self.h = round(width / STEP) + 1, round(height / STEP) + 1
        self.items = []  # pads and holes: (kind, layers, net, geometry)
        self.wires = {}  # tracks and vias of each net, in the same form
        self.price = {}  # of crossing a net
        self.outside = {}

    def add_circle(self, x, y, radius, layers, net):
        self.items.append(("circle", layers, net, (x, y, radius)))

    def add_box(self, x0, y0, x1, y1, layers, net):
        self.items.append(("box", layers, net, (x0, y0, x1, y1)))

    def blocked(self, net, reach, edge, allowed):
        """For each layer, what it costs to have the middle of a track or via in a cell. -1 is never."""
        if edge not in self.outside:
            self.outside[edge] = np.array([[-int(not allowed(i * STEP, j * STEP, edge)) for i in range(self.w)] for j in range(self.h)])
        out = [self.outside[edge].copy(), self.outside[edge].copy()]
        for other, wires in self.wires.items():
            if other != net:
                self.mark(out, wires, net, reach, self.price.get(other, 30))
        self.mark(out, self.items, net, reach, -1)
        return [o.ravel().tolist() for o in out]

    def crosses(self, other, cells, reach):
        """True when the path comes too near the other net's tracks."""
        out = [np.zeros((self.h, self.w), int), np.zeros((self.h, self.w), int)]
        self.mark(out, self.wires[other], None, reach, 1)
        return any(out[layer][j, i] for layer, i, j in cells)

    def mark(self, out, items, net, reach, price):
        for kind, layers, other, g in items:
            if other == net and other is not None:
                continue
            if kind == "circle":
                bounds = (g[0] - g[2], g[1] - g[2], g[0] + g[2], g[1] + g[2])
            elif kind == "box":
                bounds = g
            else:
                x0, y0, x1, y1, half = g
                bounds = (min(x0, x1) - half, min(y0, y1) - half, max(x0, x1) + half, max(y0, y1) + half)
            i0, i1 = max(0, int((bounds[0] - reach) / STEP)), min(self.w, int((bounds[2] + reach) / STEP) + 2)
            j0, j1 = max(0, int((bounds[1] - reach) / STEP)), min(self.h, int((bounds[3] + reach) / STEP) + 2)
            y, x = np.mgrid[j0:j1, i0:i1] * STEP
            if kind == "circle":
                near = np.hypot(x - g[0], y - g[1]) - g[2]
            elif kind == "box":
                near = np.hypot(np.maximum(0, np.maximum(g[0] - x, x - g[2])), np.maximum(0, np.maximum(g[1] - y, y - g[3])))
            else:
                length = (x1 - x0) ** 2 + (y1 - y0) ** 2 or 1e-9
                t = np.clip(((x - x0) * (x1 - x0) + (y - y0) * (y1 - y0)) / length, 0, 1)
                near = np.hypot(x - x0 - t * (x1 - x0), y - y0 - t * (y1 - y0)) - half
            for layer in layers:
                part = out[layer][j0:j1, i0:i1]
                close = (near < reach - 1e-6) & (part >= 0)
                part[close] = price if price < 0 else np.maximum(part[close], price)

    def path(self, starts, goals, tracks, vias):
        """Cells of the cheapest path as (layer, i, j), or None."""
        goals = set(goals)
        gi, gj = [g[1] for g in goals], [g[2] for g in goals]
        box = min(gi), max(gi), min(gj), max(gj)

        def left(i, j):
            dx, dy = max(box[0] - i, 0, i - box[1]), max(box[2] - j, 0, j - box[3])
            return 10 * max(dx, dy) + 4 * min(dx, dy)
        best, before, queue = {}, {}, []
        for s in starts:
            best[s] = 0
            heapq.heappush(queue, (left(s[1], s[2]), 0, s, 0))
        moves = [(1, 0, 10), (-1, 0, 10), (0, 1, 10), (0, -1, 10), (1, 1, 14), (1, -1, 14), (-1, 1, 14), (-1, -1, 14)]
        while queue:
            _, cost, cell, way = heapq.heappop(queue)
            if best[cell] < cost:
                continue
            if cell in goals:
                out = [cell]
                while cell in before:
                    cell = before[cell]
                    out.append(cell)
                return out[::-1]
            layer, i, j = cell
            nexts = []
            for n, (di, dj, c) in enumerate(moves, 1):
                a, b = i + di, j + dj
                if 0 <= a < self.w and 0 <= b < self.h and (toll := tracks[layer][b * self.w + a]) >= 0:
                    nexts.append(((layer, a, b), n, toll + c + (TURN if way and way != n else 0)))
            k = j * self.w + i
            if vias[0][k] >= 0 and vias[1][k] >= 0:
                nexts.append(((1 - layer, i, j), 0, LAYER_CHANGE + vias[0][k] + vias[1][k]))
            for nxt, n, c in nexts:
                if cost + c < best.get(nxt, 1e9):
                    best[nxt] = cost + c
                    before[nxt] = cell
                    heapq.heappush(queue, (cost + c + left(nxt[1], nxt[2]), cost + c, nxt, n))
        return None
