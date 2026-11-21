import numpy as np


class Advisor:
    names = ("w1", "b1", "w2", "b2")

    def __init__(self, n_in, n_hidden, rng, prior=0.9):
        self.w1 = rng.normal(0, np.sqrt(2.0 / n_in), (n_in, n_hidden)).astype(np.float32)
        self.b1 = np.zeros(n_hidden, np.float32)
        self.w2 = rng.normal(0, np.sqrt(1.0 / n_hidden), (n_hidden,)).astype(np.float32)
        self.b2 = np.float32(np.log(prior / (1 - prior)))
        self.m = {k: np.zeros_like(np.asarray(getattr(self, k))) for k in self.names}
        self.v = {k: np.zeros_like(np.asarray(getattr(self, k))) for k in self.names}
        self.steps = 0

    def forward(self, x):
        pre = x @ self.w1 + self.b1
        act = np.maximum(pre, 0)
        z = act @ self.w2 + self.b2
        return pre, act, 1.0 / (1.0 + np.exp(-np.clip(z, -30, 30)))

    def gradients(self, x, y, l2):
        pre, act, p = self.forward(x)
        dz = (p - y) / len(y)
        da = np.outer(dz, self.w2) * (pre > 0)
        return {"w2": act.T @ dz + l2 * self.w2 / len(y), "b2": np.float32(dz.sum()),
                "w1": x.T @ da + l2 * self.w1 / len(y), "b1": da.sum(0)}

    def step(self, x, y, l2, lr=1e-3, beta1=0.9, beta2=0.999, eps=1e-8):
        grads = self.gradients(x, y, l2)
        self.steps += 1
        for k in self.names:
            self.m[k] = beta1 * self.m[k] + (1 - beta1) * grads[k]
            self.v[k] = beta2 * self.v[k] + (1 - beta2) * grads[k] ** 2
            m_hat = self.m[k] / (1 - beta1 ** self.steps)
            v_hat = self.v[k] / (1 - beta2 ** self.steps)
            value = np.asarray(getattr(self, k)) - lr * m_hat / (np.sqrt(v_hat) + eps)
            setattr(self, k, value.astype(np.float32))

    def predict(self, x, convert, batch=8192):
        return np.concatenate([self.forward(convert(x[i:i + batch]))[2] for i in range(0, len(x), batch)])

    def state(self):
        return {k: np.array(getattr(self, k)) for k in self.names}

    def load_state(self, state):
        for k, v in state.items():
            setattr(self, k, v)

    def save(self, path, half, n_features):
        with open(path, "w") as f:
            f.write("%d %d %d %d\n" % (half, half, n_features, len(self.b1)))
            for values in (self.w1.reshape(-1), self.b1, self.w2):
                f.write(" ".join("%.7g" % v for v in values) + "\n")
            f.write("%.7g\n" % float(self.b2))


def log_loss(y, p):
    p = np.clip(p, 1e-7, 1 - 1e-7)
    return float(-np.mean(y * np.log(p) + (1 - y) * np.log(1 - p)))
