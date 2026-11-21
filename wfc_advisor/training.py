import json
import time

import numpy as np
from sklearn.metrics import roc_auc_score

from .network import Advisor, log_loss
from .records import as_inputs, load_records, local_label, split_by_run, targets


def fit(net, x, y, train, val, rng, l2, epochs=40, patience=3, batch=512):
    best, best_state, bad, history = np.inf, net.state(), 0, []
    for epoch in range(epochs):
        order = np.flatnonzero(train)
        rng.shuffle(order)
        for s in range(0, len(order), batch):
            b = order[s:s + batch]
            net.step(as_inputs(x[b]), y[b], l2)
        loss = log_loss(y[val], net.predict(x[val], as_inputs))
        history.append(loss)
        print(f"epoch {epoch + 1}  validation loss {loss:.4f}", flush=True)
        if loss < best - 1e-5:
            best, best_state, bad = loss, net.state(), 0
        else:
            bad += 1
            if bad >= patience:
                break
    net.load_state(best_state)
    return history


def evaluate(net, d, x, part, kind, y, usable):
    if kind == "mix":
        test = (part == 2) & usable & (d["ok"] == -1)
        p = net.predict(x[test], as_inputs)
        return {"test_brier": float(np.mean((p - y[test]) ** 2))}
    test = (part == 2) & usable
    p = net.predict(x[test], as_inputs)
    local, local_usable = local_label(d)
    keep = local_usable[test]
    return {"test_auc": float(roc_auc_score(y[test], p)),
            "test_auc_local_label": float(roc_auc_score(local[test][keep], p[keep]))}


def train_advisor(data_paths, out_path, game, kind="local", seed=1, hidden=32, l2=1e-3, half=8, report=None):
    d, outcomes = load_records(data_paths, game.rows, half)
    y, usable = targets(d, outcomes, kind, half)
    part, rng = split_by_run(d["run"], seed)
    net = Advisor(d["x"].shape[1], hidden, rng)
    started = time.time()
    history = fit(net, d["x"], y, (part == 0) & usable, (part == 1) & usable, rng, l2)
    result = {"label": kind, "seed": seed, "records": int(len(d)), "epochs": len(history),
              "seconds": round(time.time() - started, 1)}
    result.update(evaluate(net, d, d["x"], part, kind, y, usable))
    net.save(out_path, half, d["x"].shape[1])
    if report:
        json.dump(result, open(report, "w"), indent=1)
    print(json.dumps(result))
    return result
