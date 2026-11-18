"""Page-replacement algorithms: FIFO, LRU, Optimal and Clock (second chance)."""

ALGORITHMS = ("FIFO", "LRU", "Optimal", "Clock")


def _validate(refs, frames):
    refs = [int(x) for x in refs]
    frames = int(frames)
    if not refs:
        raise ValueError("Enter at least one page reference")
    if frames <= 0:
        raise ValueError("Frame count must be positive")
    return refs, frames


def simulate_pages(references, frame_count, algorithm="LRU"):
    refs, capacity = _validate(references, frame_count)
    if algorithm not in ALGORITHMS:
        raise ValueError("Algorithm must be one of: " + ", ".join(ALGORITHMS))

    frames = []                       # resident pages (FIFO/LRU/Optimal)
    queue, last_used = [], {}         # FIFO arrival order / LRU recency
    slots = [None] * capacity         # Clock: fixed circular buffer of frames
    ref_bit = [0] * capacity          # Clock: the "use" bit of each slot
    hand = 0                          # Clock: next candidate for eviction
    rows, faults = [], 0

    for i, page in enumerate(refs):
        evicted = None
        if algorithm == "Clock":
            hit = page in slots
            if hit:
                ref_bit[slots.index(page)] = 1
            else:
                faults += 1
                # Sweep: a set bit gets a second chance (cleared), a clear bit is evicted.
                while slots[hand] is not None and ref_bit[hand]:
                    ref_bit[hand] = 0
                    hand = (hand + 1) % capacity
                evicted = slots[hand]
                slots[hand], ref_bit[hand] = page, 1
                hand = (hand + 1) % capacity
            shown = list(slots)
        else:
            hit = page in frames
            if not hit:
                faults += 1
                if len(frames) < capacity:
                    frames.append(page)
                    queue.append(page)
                else:
                    if algorithm == "FIFO":
                        victim = queue.pop(0)
                    elif algorithm == "LRU":
                        victim = min(frames, key=lambda p: last_used[p])
                    else:  # Optimal: evict the page used farthest in the future (or never)
                        future = refs[i + 1:]
                        distance = {p: (future.index(p) if p in future else float("inf"))
                                    for p in frames}
                        victim = max(frames, key=lambda p: distance[p])
                    evicted = victim
                    frames[frames.index(victim)] = page
                    if algorithm == "FIFO":
                        queue.append(page)
            last_used[page] = i
            shown = list(frames) + [None] * (capacity - len(frames))
        row = {"reference": page, "frames": shown,
               "result": "HIT" if hit else "FAULT", "evicted": evicted}
        if algorithm == "Clock":
            row["ref_bits"] = list(ref_bit)
            row["hand"] = hand
        rows.append(row)

    return {"algorithm": algorithm, "references": refs, "frame_count": capacity,
            "faults": faults, "hits": len(refs) - faults,
            "fault_rate": round(faults / len(refs) * 100, 2), "steps": rows}


def fault_count(refs, frames, algorithm):
    return simulate_pages(refs, frames, algorithm)["faults"]


def belady_sweep(references, max_frames=8):
    """Fault counts for 1..max_frames frames under every algorithm.

    Belady's anomaly = giving a process *more* frames makes it fault *more*.
    FIFO can do this; LRU and Optimal are "stack algorithms" and never can.
    """
    refs = [int(x) for x in references]
    max_frames = int(max_frames)
    if not refs:
        raise ValueError("Enter at least one page reference")
    if not 2 <= max_frames <= 20:
        raise ValueError("max_frames must be between 2 and 20")
    series = {a: [fault_count(refs, f, a) for f in range(1, max_frames + 1)] for a in ALGORITHMS}
    anomalies = []
    for algo, counts in series.items():
        for f in range(1, max_frames):
            if counts[f] > counts[f - 1]:
                anomalies.append({"algorithm": algo, "frames_from": f, "frames_to": f + 1,
                                  "faults_from": counts[f - 1], "faults_to": counts[f]})
    return {"frames": list(range(1, max_frames + 1)), "series": series,
            "anomalies": anomalies, "distinct_pages": len(set(refs))}
