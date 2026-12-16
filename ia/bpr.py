"""BPR (Bayesian Personalized Ranking) en NumPy y comparacion con popularidad / SVD / contenido.

Funcion de coste (se minimiza):   J = - sum_{(u,i,j)} log sigma( s(u,i) - s(u,j) )  +  lam * ||Theta||^2
   i = receta que le gusto a u (>=4),  j = receta al azar,  s(u,i) = p_u . q_i
   q_i = E_i                (BPR-MF)            -> solo recetas vistas en entrenamiento
   q_i = E_i + F_i W        (BPR-contenido)     -> F_i = ingredientes raros + etiquetas; (F_i W) sirve para platos NUEVOS
Dos pruebas: (A) habitual, receta oculta vs todas; (B) PLATOS NUEVOS: 10% de recetas fuera del entrenamiento.
Uso:  .venv\\Scripts\\python -I bpr.py
"""
import json, time
import numpy as np, pandas as pd, scipy.sparse as sp
from sklearn.decomposition import TruncatedSVD
from sklearn.preprocessing import normalize

D = "datos_foodcom/"
rng = np.random.default_rng(0)

# --- datos y caracteristicas (igual que entrenar.py) -------------------------
rec = pd.read_csv(D + "PP_recipes.csv", usecols=["id", "ingredient_ids"])
rec_idx = {rid: k for k, rid in enumerate(rec["id"])}
n_ingr = int(pd.read_csv(D + "ingr_map.csv").id.max()) + 1
rows, cols = [], []
for k, s in enumerate(rec["ingredient_ids"]):
    ids = json.loads(s); rows += [k] * len(ids); cols += ids
X = sp.csr_matrix((np.ones(len(rows), np.float32), (rows, cols)), shape=(len(rec), n_ingr)); X.data[:] = 1.0
df_ = np.asarray(X.sum(0)).ravel()
idf = np.log((1 + len(rec)) / (1 + df_)).astype(np.float32) + 1
Xr = normalize(X.multiply((df_ < 0.05 * len(rec)).astype(np.float32)).tocsr().multiply(idf).tocsr())
META = {"time-to-make", "course", "main-ingredient", "preparation", "dietary", "cuisine", "occasion", "low-in-something",
        "equipment", "number-of-servings", "taste-mood", "easy", "beginner-cook", "inexpensive", "healthy"}
raw = pd.read_csv(D + "RAW_recipes/RAW_recipes.csv", usecols=["id", "tags"]).set_index("id").loc[rec["id"]]
tagl = [[t for t in json.loads(s.replace("'", '"')) if t not in META and "-or-less" not in t] for s in raw["tags"]]
tc = pd.Series([t for l in tagl for t in l]).value_counts()
tvoc = {t: j for j, t in enumerate(tc[tc >= 100].index)}
tr, tcn = zip(*[(k, tvoc[t]) for k, l in enumerate(tagl) for t in l if t in tvoc])
T = sp.csr_matrix((np.ones(len(tr), np.float32), (tr, tcn)), shape=(len(rec), len(tvoc)))
tidf = (np.log((1 + len(rec)) / (1 + np.asarray(T.sum(0)).ravel())) + 1).astype(np.float32)
F = normalize(sp.hstack([Xr, 0.7 * normalize(T.multiply(tidf).tocsr())]).tocsr()).astype(np.float32)   # caracteristicas de plato

it = pd.read_csv(D + "RAW_interactions/RAW_interactions.csv", usecols=["user_id", "recipe_id", "date", "rating"])
it = it[it.recipe_id.isin(rec_idx) & (it.rating >= 4)].copy()
it["item"] = it.recipe_id.map(rec_idx)
cnt = it.groupby("user_id").size()
it = it[it.user_id.isin(cnt[cnt >= 5].index)].sort_values(["user_id", "date"])
it["u"] = it.user_id.astype("category").cat.codes
n_u, n_i = int(it.u.max()) + 1, len(rec)
last = it.groupby("u").tail(1)
train = it.drop(last.index)
held = dict(zip(last.u, last["item"]))
eval_users = rng.choice(n_u, size=min(3000, n_u), replace=False)
print(f"usuarios={n_u} recetas={n_i} train={len(train)} caracteristicas={F.shape[1]}")


def z(a):
    return (a - a.mean(1, keepdims=True)) / (a.std(1, keepdims=True) + 1e-9)


def entrenar_bpr(us, its, F=None, k=64, epochs=25, lr=0.03, lam=0.01, B=1024, pool=None, seed=0):
    r = np.random.default_rng(seed)
    P = (0.1 * r.standard_normal((n_u, k))).astype(np.float32)
    E = (0.1 * r.standard_normal((n_i, k))).astype(np.float32)
    W = (0.01 * r.standard_normal((F.shape[1], k))).astype(np.float32) if F is not None else None
    pool = np.arange(n_i) if pool is None else pool
    hist = []
    for ep in range(epochs):
        perm = r.permutation(len(us)); loss = 0.0
        for b in range(0, len(perm), B):
            ix = perm[b:b + B]; u, i = us[ix], its[ix]; j = pool[r.integers(0, len(pool), len(ix))]
            pu, qi, qj = P[u], E[i], E[j]
            if F is not None:
                qi = qi + F[i] @ W; qj = qj + F[j] @ W
            x = (pu * (qi - qj)).sum(1)
            g = (1 / (1 + np.exp(np.clip(x, -30, 30)))).astype(np.float32)          # sigma(-x)
            loss += np.log1p(np.exp(-np.clip(x, -30, 30))).sum()
            gi = g[:, None] * pu
            np.add.at(P, u, lr * (g[:, None] * (qi - qj) - lam * pu))
            np.add.at(E, i, lr * (gi - lam * E[i]))
            np.add.at(E, j, lr * (-gi - lam * E[j]))
            if F is not None:
                W += lr * ((F[i].T @ gi) - (F[j].T @ gi) - 0.1 * lam * W)
        hist.append(loss / len(us))
        if ep % 5 == 4 or ep == 0:
            print(f"   epoca {ep+1:2d}  coste J (log-loss medio) = {hist[-1]:.4f}", flush=True)
    return P, E, W, hist


def metricas(res, n):
    return pd.DataFrame(res).T / n


# =============== A) prueba habitual: receta oculta contra todas las demas ================
R = sp.csr_matrix((np.ones(len(train), np.float32), (train.u, train["item"])), shape=(n_u, n_i))
pop = np.asarray(R.sum(0)).ravel().astype(np.float32)
V = TruncatedSVD(64, random_state=0).fit(R).components_.astype(np.float32)
us_a, it_a = train.u.values.astype(np.int64), train["item"].values.astype(np.int64)
print("\n[A] BPR-MF (factores libres)"); P1, E1, _, h1 = entrenar_bpr(us_a, it_a)
print("[A] BPR-contenido (E + F.W)"); P2, E2, W2, h2 = entrenar_bpr(us_a, it_a, F=F)
Q2 = E2 + F @ W2; Qc2 = (F @ W2)

K = (10, 50)
nombres = ["popularidad", "svd", "bpr_mf", "bpr_contenido", "bpr_solo_contenido"]
res = {m: {f"R@{k}": 0.0 for k in K} | {"NDCG@10": 0.0, "HR@10/100": 0.0} for m in nombres}
for b in range(0, len(eval_users), 100):
    us = eval_users[b:b + 100]; Ru = R[us]
    S = {"popularidad": np.tile(pop, (len(us), 1)), "svd": (Ru @ V.T) @ V, "bpr_mf": P1[us] @ E1.T,
         "bpr_contenido": P2[us] @ Q2.T, "bpr_solo_contenido": P2[us] @ Qc2.T}
    r_, c_ = Ru.nonzero(); tgt = np.array([held[u] for u in us])
    for m, s in S.items():
        s = s.copy(); s[r_, c_] = -np.inf
        tv = s[np.arange(len(us)), tgt]; rank = (s > tv[:, None]).sum(1)
        for k in K: res[m][f"R@{k}"] += (rank < k).sum()
        res[m]["NDCG@10"] += np.where(rank < 10, 1 / np.log2(rank + 2), 0).sum()
        ns = np.take_along_axis(s, rng.integers(0, n_i, (len(us), 99)), 1)
        res[m]["HR@10/100"] += ((ns > tv[:, None]).sum(1) < 10).sum()
tabA = metricas(res, len(eval_users)); tabA.to_csv("bpr_resultados_A.csv")
print(f"\n[A] Evaluacion habitual ({len(eval_users)} usuarios, ranking contra {n_i} recetas)"); print(tabA.round(4).to_string())

# =============== B) PLATOS NUEVOS: 10% de recetas jamas vistas en el entrenamiento ================
cold = np.zeros(n_i, bool); cold[rng.choice(n_i, n_i // 10, replace=False)] = True
warm_idx = np.where(~cold)[0]; cold_idx = np.where(cold)[0]
trw = train[~cold[train["item"].values]]
Rw = sp.csr_matrix((np.ones(len(trw), np.float32), (trw.u, trw["item"])), shape=(n_u, n_i))
print(f"\n[B] platos nuevos: {cold.sum()} recetas ocultas; entrenando solo con {len(trw)} interacciones")
Pb, Eb, Wb, hb = entrenar_bpr(trw.u.values.astype(np.int64), trw["item"].values.astype(np.int64), F=F, pool=warm_idx)
Qcb = F @ Wb
us_b = np.array([u for u in range(n_u) if cold[held[u]]]); us_b = rng.choice(us_b, size=min(2000, len(us_b)), replace=False)
resb = {m: 0 for m in ("azar", "contenido_coseno", "bpr_contenido")}
for b in range(0, len(us_b), 100):
    us = us_b[b:b + 100]; tgt = np.array([held[u] for u in us])
    cand = np.concatenate([tgt[:, None], rng.choice(cold_idx, (len(us), 99))], 1)       # 1 plato oculto + 99 platos nuevos al azar
    prof = normalize(Rw[us] @ F)
    S = {"azar": rng.random(cand.shape),
         "contenido_coseno": np.stack([(prof[r] @ F[cand[r]].T).toarray().ravel() for r in range(len(us))]),
         "bpr_contenido": np.einsum("uk,uck->uc", Pb[us], np.asarray(Qcb)[cand])}
    for m, s in S.items():
        resb[m] += ((s[:, 1:] > s[:, :1]).sum(1) < 10).sum()
tabB = pd.Series({m: v / len(us_b) for m, v in resb.items()}, name="HR@10/100 (platos nuevos)")
tabB.to_csv("bpr_resultados_B.csv")
print(f"\n[B] Platos NUEVOS ({len(us_b)} usuarios): plato oculto entre 100 candidatos nuevos; al azar = 0.10"); print(tabB.round(4).to_string())
pd.DataFrame({"epoca": range(1, len(h1) + 1), "J_bpr_mf": h1, "J_bpr_contenido": h2}).to_csv("bpr_coste.csv", index=False)
