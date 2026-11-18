"""Banker's algorithm: safety check and resource-request (avoidance) check."""
def safety_check(allocation, maximum, available):
    if len(allocation) != len(maximum):
        raise ValueError("Allocation and Maximum must have the same process count")
    if not allocation: raise ValueError("At least one process is required")
    resources = len(available)
    if any(len(row) != resources for row in allocation + maximum):
        raise ValueError("Every matrix row must match the Available vector length")
    if any(x < 0 for row in allocation + maximum for x in row) or any(x < 0 for x in available):
        raise ValueError("Resource counts cannot be negative")
    need = [[maximum[p][r] - allocation[p][r] for r in range(resources)] for p in range(len(allocation))]
    if any(x < 0 for row in need for x in row):
        raise ValueError("Maximum demand cannot be smaller than current allocation")
    work = list(available)
    finish = [False] * len(allocation)
    sequence, rounds = [], []
    while True:
        progressed = False
        for p in range(len(allocation)):
            if not finish[p] and all(need[p][r] <= work[r] for r in range(resources)):
                before = list(work)
                work = [work[r] + allocation[p][r] for r in range(resources)]
                finish[p] = True
                sequence.append(f"P{p}")
                rounds.append({"process": f"P{p}", "need": need[p], "work_before": before, "work_after": list(work)})
                progressed = True
        if not progressed: break
    return {"safe": all(finish), "safe_sequence": sequence if all(finish) else [],
            "need": need, "unfinished": [f"P{i}" for i, done in enumerate(finish) if not done],
            "steps": rounds}


def request_check(allocation, maximum, available, process, request):
    """Banker's resource-request algorithm: should P<process> be granted `request` right now?

    1. The request may not exceed what the process declared it still needs.
    2. If it exceeds what is free right now, the process must wait.
    3. Otherwise pretend to grant it and run the safety check on the resulting state.
       Grant only if the new state is still safe (this is *deadlock avoidance*).
    """
    base = safety_check(allocation, maximum, available)   # also validates the shapes
    resources = len(available)
    process = int(process)
    if not 0 <= process < len(allocation):
        raise ValueError("Unknown process index")
    if len(request) != resources or any(x < 0 for x in request):
        raise ValueError("Request must be a non-negative vector matching Available")
    need = base["need"][process]
    if any(request[r] > need[r] for r in range(resources)):
        return {"decision": "ERROR", "granted": False,
                "reason": f"P{process} asked for more than its declared maximum claim.",
                "need": need}
    if any(request[r] > available[r] for r in range(resources)):
        return {"decision": "WAIT", "granted": False,
                "reason": "Not enough resources are free right now; the process must wait.",
                "need": need}
    new_alloc = [list(row) for row in allocation]
    new_alloc[process] = [new_alloc[process][r] + request[r] for r in range(resources)]
    new_avail = [available[r] - request[r] for r in range(resources)]
    after = safety_check(new_alloc, maximum, new_avail)
    if after["safe"]:
        return {"decision": "GRANT", "granted": True,
                "reason": "The state after granting is safe.",
                "safe_sequence": after["safe_sequence"], "available_after": new_avail}
    return {"decision": "DENY", "granted": False,
            "reason": "Granting would leave the system in an UNSAFE state, so the request is "
                      "refused even though the resources are free.",
            "unfinished": after["unfinished"], "available_after": new_avail}
