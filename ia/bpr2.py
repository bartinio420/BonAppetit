"""BPR afinado (validacion + parada anticipada) y CLIENTE NUEVO (arranque en frio de usuario).

Etapa 1: busca lam / lam_w con VALIDACION (penultima receta de cada usuario) en el escenario de platos nuevos.
Etapa 2: con la mejor config, reentrena SIN los usuarios de prueba y los trata como clientes nuevos: solo se conocen
         n platos que 'dicen que les gustan'. Se prueban 4 formas de construir su vector p_u:
         - contenido_coseno : coseno entre los platos declarados y el plato candidato (sin BPR)
         - bpr_media        : p_u = media de q_i de los platos declarados
         - bpr_foldin       : p_u refinado con pasos BPR sobre los n platos declarados (resto del modelo congelado)
         - bpr_ingredientes : p_u = (ingredientes declarados) @ W   -> no necesita ningun plato conocido
Uso:  .venv\\Scripts\\python -I bpr2.py
"""
import json, time
import numpy as np, pandas as pd, scipy.sparse as sp
from sklearn.preprocessing import normalize

D = "datos_foodcom/"
rng = np.random.default_rng(0)

# --- datos y caracteristicas (igual que bpr.py) -------------------------------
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
F = normalize(sp.hstack([Xr, 0.7 * normalize(T.multiply(tidf).tocsr())]).tocsr()).astype(np.float32)
d_ing = Xr.shape[1]

it = pd.read_csv(D + "RAW_interactions/RAW_interactions.csv", usecols=["user_id", "recipe_id", "date", "rating"])
it = it[it.recipe_id.isin(rec_idx) & (it.rating >= 4)].copy()
it["item"] = it.recipe_id.map(rec_idx)
cnt = it.groupby("user_id").size()
it = it[it.user_id.isin(cnt[cnt >= 5].index)].sort_values(["user_id", "date"])
it["u"] = it.user_id.astype("category").cat.codes
n_u, n_i = int(it.u.max()) + 1, len(rec)
g = it.groupby("u")
test_row, val_row = g.tail(1), g.nth(-2)
train = it.drop(test_row.index).drop(val_row.index)
test_item, val_item = dict(zip(test_row.u, test_row["item"])), dict(zip(val_row.u, val_row["item"]))

cold = np.zeros(n_i, bool); cold[rng.choice(n_i, n_i // 10, replace=False)] = True      # 10% platos 'nuevos'
warm_idx, cold_idx = np.where(~cold)[0], np.where(cold)[0]
tr_w = train[~cold[train["item"].values]]

def candidatos(users, objetivo, seed):
    r = np.random.default_rng(seed)
    return np.concatenate([np.array([objetivo[u] for u in users])[:, None], r.choice(cold_idx, (len(users), 99))], 1)

us_val = np.array([u for u in range(n_u) if cold[val_item[u]]])
us_test = np.array([u for u in range(n_u) if cold[test_item[u]]])
cand_val, cand_test = candidatos(us_val, val_item, 1), candidatos(us_test, test_item, 2)
print(f"usuarios={n_u} train(warm)={len(tr_w)} val_users={len(us_val)} test_users={len(us_test)}", flush=True)

def hr(P, Qc, us, cand):                         # HR@10/100: plato oculto entre 100 platos NUEVOS
    s = np.einsum("uk,uck->uc", P[us], Qc[cand])
    return float(((s[:, 1:] > s[:, :1]).sum(1) < 10).mean())

def entrenar(tab, lam, lam_w, epochs=30, k=64, lr=0.03, B=1024, seed=0, eval_every=3, patience=2, monitor=None):
    r = np.random.default_rng(seed)
    us, its = tab.u.values.astype(np.int64), tab["item"].values.astype(np.int64)
    P = (0.1 * r.standard_normal((n_u, k))).astype(np.float32)
    E = (0.1 * r.standard_normal((n_i, k))).astype(np.float32)
    W = (0.01 * r.standard_normal((F.shape[1], k))).astype(np.float32)
    best, best_ep, bad, traza, snap = -1, 0, 0, [], None
    for ep in range(1, epochs + 1):
        perm = r.permutation(len(us)); loss = 0.0
        for b in range(0, len(perm), B):
            ix = perm[b:b + B]; u, i = us[ix], its[ix]; j = warm_idx[r.integers(0, len(warm_idx), len(ix))]
            pu = P[u]; qi = E[i] + F[i] @ W; qj = E[j] + F[j] @ W
            x = np.clip((pu * (qi - qj)).sum(1), -30, 30)
            gg = (1 / (1 + np.exp(x))).astype(np.float32)
            loss += np.log1p(np.exp(-x)).sum()
            gi = gg[:, None] * pu
            np.add.at(P, u, lr * (gg[:, None] * (qi - qj) - lam * pu))
            np.add.at(E, i, lr * (gi - lam * E[i])); np.add.at(E, j, lr * (-gi - lam * E[j]))
            W += lr * ((F[i].T @ gi) - (F[j].T @ gi) - lam_w * W)
        if ep % eval_every == 0 and monitor:
            v = monitor(P, F @ W); traza.append((ep, loss / len(us), v))
            if v > best: best, best_ep, bad, snap = v, ep, 0, (P.copy(), E.copy(), W.copy())
            else:
                bad += 1
                if bad >= patience: break
    return (snap if snap else (P, E, W)), best, best_ep, traza

# =============== ETAPA 1: afinar regularizacion con validacion ===============
GRID = [(0.01, 0.001), (0.05, 0.001), (0.2, 0.001), (0.05, 0.01), (0.05, 0.05), (0.2, 0.05)]
res1 = []
for lam, lam_w in GRID:
    t0 = time.time()
    (P, E, W), best, ep, traza = entrenar(tr_w, lam, lam_w, monitor=lambda P, Qc: hr(P, Qc, us_val, cand_val))
    test = hr(P, F @ W, us_test, cand_test)
    res1.append(dict(lam=lam, lam_w=lam_w, mejor_epoca=ep, HR_val=round(best, 4), HR_test=round(test, 4),
                     J_final=round(traza[-1][1], 4), traza_val=[round(v, 3) for _, _, v in traza], seg=int(time.time() - t0)))
    print(res1[-1], flush=True)
tab1 = pd.DataFrame(res1); tab1.to_csv("bpr2_etapa1.csv", index=False)
mejor = tab1.sort_values("HR_val", ascending=False).iloc[0]
print(f"\nMejor por VALIDACION: lam={mejor.lam} lam_w={mejor.lam_w} epoca={mejor.mejor_epoca}  HR_val={mejor.HR_val}  HR_test={mejor.HR_test}", flush=True)

# =============== ETAPA 2: cliente nuevo (sin historial) ===============
r2 = np.random.default_rng(5)
nuevos = r2.choice(us_test, size=min(2000, len(us_test)), replace=False)
ex = set(nuevos.tolist())
tr_ex = tr_w[~tr_w.u.isin(ex)]                                     # los clientes nuevos NO estan en el entrenamiento
print(f"\nReentrenando sin {len(nuevos)} usuarios (clientes nuevos); epocas={int(mejor.mejor_epoca)}", flush=True)
(P, E, W), _, _, _ = entrenar(tr_ex, float(mejor.lam), float(mejor.lam_w), epochs=int(mejor.mejor_epoca), eval_every=999)
Q = E + F @ W; Qc = F @ W
hist = tr_w[tr_w.u.isin(ex)].sort_values(["u", "date"])             # platos conocidos (warm) de cada cliente, en orden cronologico
cand = candidatos(nuevos, test_item, 3)
kk = P.shape[1]

def evaluar(n):
    por_u = hist.groupby("u")["item"].apply(lambda s: s.values)
    sel = np.array([i for i, u in enumerate(nuevos) if u in por_u.index and len(por_u[u]) >= n])
    decl = np.stack([por_u[nuevos[i]][:n] for i in sel])                 # (U, n) platos declarados
    c = cand[sel]; U = len(sel)
    def hr_s(s): return float(((s[:, 1:] > s[:, :1]).sum(1) < 10).mean())
    out = {"azar": hr_s(np.random.default_rng(9).random(c.shape))}
    Fd = np.stack([np.asarray(F[decl[u]].sum(0)).ravel() for u in range(U)])
    Fd = normalize(sp.csr_matrix(Fd))
    out["contenido_coseno"] = hr_s(np.stack([(Fd[u] @ F[c[u]].T).toarray().ravel() for u in range(U)]))
    p_media = Q[decl].mean(1)                                            # (U, k)
    out["bpr_media"] = hr_s(np.einsum("uk,uck->uc", p_media, Qc[c]))
    p = p_media.copy(); rr = np.random.default_rng(11)
    for _ in range(30):                                                   # fold-in: pasos BPR solo sobre p_u
        j = warm_idx[rr.integers(0, len(warm_idx), (U, n))]
        d = Q[decl] - Q[j]; x = np.clip((p[:, None, :] * d).sum(2), -30, 30)
        gg = 1 / (1 + np.exp(x)); p += 0.05 * ((gg[:, :, None] * d).sum(1) - float(mejor.lam) * p)
    out["bpr_foldin"] = hr_s(np.einsum("uk,uck->uc", p, Qc[c]))
    ing = normalize(sp.csr_matrix(np.stack([np.asarray(Xr[decl[u]].sum(0)).ravel() for u in range(U)])))
    ing = sp.hstack([ing * 0.82, sp.csr_matrix((U, F.shape[1] - d_ing), dtype=np.float32)]).tocsr()   # solo ingredientes, sin etiquetas
    out["bpr_ingredientes"] = hr_s(np.einsum("uk,uck->uc", np.asarray(ing @ W), Qc[c]))
    return U, out

filas = []
for n in (1, 3, 5):
    U, o = evaluar(n); o["n_platos_declarados"] = n; o["usuarios"] = U; filas.append(o)
tab2 = pd.DataFrame(filas).set_index("n_platos_declarados"); tab2.to_csv("bpr2_etapa2.csv")
print("\nCLIENTE NUEVO + PLATOS NUEVOS: HR@10/100 (azar = 0.10)"); print(tab2.round(4).to_string())
