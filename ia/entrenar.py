"""Entrena y evalua recomendadores sobre Food.com (PP_recipes + RAW_interactions + ingr_map).

Uso:  .venv\\Scripts\\python -I entrenar.py
Split: por usuario, se oculta su ULTIMA receta bien calificada (>=4) por fecha (leave-last-out).
"""
import json, time
import numpy as np, pandas as pd, scipy.sparse as sp
from sklearn.decomposition import TruncatedSVD
from sklearn.preprocessing import normalize

D = "datos_foodcom/"
rng = np.random.default_rng(0)

# --- datos -----------------------------------------------------------------
ingr = pd.read_csv(D + "ingr_map.csv").drop_duplicates("id").set_index("id")["replaced"].to_dict()
n_ingr = max(ingr) + 1
rec = pd.read_csv(D + "PP_recipes.csv", usecols=["id", "ingredient_ids"])
rec_idx = {rid: k for k, rid in enumerate(rec["id"])}
rows, cols = [], []
for k, s in enumerate(rec["ingredient_ids"]):
    ids = json.loads(s)
    rows += [k] * len(ids); cols += ids
X = sp.csr_matrix((np.ones(len(rows), np.float32), (rows, cols)), shape=(len(rec), n_ingr))
X.data[:] = 1.0
df_ = np.asarray(X.sum(0)).ravel()
idf = np.log((1 + len(rec)) / (1 + df_)).astype(np.float32) + 1
Xt = normalize(X.multiply(idf).tocsr())  # recetas x ingredientes, TF-IDF L2

# variantes de contenido: sin ingredientes ubicuos (df>5%) y con etiquetas informativas de RAW_recipes
META = {"time-to-make", "course", "main-ingredient", "preparation", "dietary", "cuisine", "occasion", "low-in-something",
        "equipment", "number-of-servings", "taste-mood", "easy", "beginner-cook", "inexpensive", "healthy"}
raw = pd.read_csv(D + "RAW_recipes/RAW_recipes.csv", usecols=["id", "name", "tags"]).set_index("id").loc[rec["id"]]
tagl = [[t for t in json.loads(s.replace("'", '"')) if t not in META and "-or-less" not in t] for s in raw["tags"]]
tc = pd.Series([t for l in tagl for t in l]).value_counts()
tvoc = {t: j for j, t in enumerate(tc[tc >= 100].index)}
tr, tcn = zip(*[(k, tvoc[t]) for k, l in enumerate(tagl) for t in l if t in tvoc])
T = sp.csr_matrix((np.ones(len(tr), np.float32), (tr, tcn)), shape=(len(rec), len(tvoc)))
tidf = (np.log((1 + len(rec)) / (1 + np.asarray(T.sum(0)).ravel())) + 1).astype(np.float32)
Tt = normalize(T.multiply(tidf).tocsr())
Xr = X.multiply((df_ < 0.05 * len(rec)).astype(np.float32)).tocsr()          # ingredientes raros
Xr = normalize(Xr.multiply(idf).tocsr())
Xc = normalize(sp.hstack([Xr, 0.7 * Tt]).tocsr())                            # raros + etiquetas
print(f"etiquetas usadas={len(tvoc)}")

it = pd.read_csv(D + "RAW_interactions/RAW_interactions.csv", usecols=["user_id", "recipe_id", "date", "rating"])
it = it[it.recipe_id.isin(rec_idx) & (it.rating >= 4)].copy()
it["item"] = it.recipe_id.map(rec_idx)
cnt = it.groupby("user_id").size()
it = it[it.user_id.isin(cnt[cnt >= 5].index)].sort_values(["user_id", "date"])
it["u"] = it.user_id.astype("category").cat.codes
n_u, n_i = it.u.max() + 1, len(rec)
print(f"usuarios={n_u} recetas={n_i} positivos={len(it)}")

last = it.groupby("u").tail(1)                      # item oculto por usuario
train = it.drop(last.index)
R = sp.csr_matrix((np.ones(len(train), np.float32), (train.u, train["item"])), shape=(n_u, n_i))
eval_users = rng.choice(n_u, size=min(3000, n_u), replace=False)
held = dict(zip(last.u, last["item"]))

# --- modelos ---------------------------------------------------------------
pop = np.asarray(R.sum(0)).ravel().astype(np.float32)
t = time.time()
svd = TruncatedSVD(64, random_state=0).fit(R)
V = svd.components_.astype(np.float32)               # 64 x items
print(f"SVD listo en {time.time()-t:.0f}s, varianza explicada={svd.explained_variance_ratio_.sum():.3f}")

def z(a):
    return (a - a.mean(1, keepdims=True)) / (a.std(1, keepdims=True) + 1e-9)

def scores(us):
    Ru = R[us]
    c = (normalize(Ru @ Xt) @ Xt.T).toarray()                # contenido: perfil de ingredientes
    s = ((Ru @ V.T) @ V)                                      # colaborativo: SVD
    p = np.tile(pop, (len(us), 1))
    c2 = (normalize(Ru @ Xr) @ Xr.T).toarray()               # ingredientes raros
    c3 = (normalize(Ru @ Xc) @ Xc.T).toarray()               # raros + etiquetas
    c4 = (normalize(Ru @ Tt) @ Tt.T).toarray()               # solo etiquetas
    lp = z(np.log1p(p))
    return {"popularidad": p, "contenido": c, "cont_raros": c2, "cont_raros+tags": c3, "cont_tags": c4, "svd": s,
            "hibrido": z(c) + z(s) + 0.5 * lp, "hibrido_c3": z(c3) + z(s) + 0.5 * lp}, Ru

def evaluar():
    K = (10, 50)
    res = {m: {f"R@{k}": 0.0 for k in K} | {"NDCG@10": 0.0, "HR@10/100": 0.0} for m in ("popularidad", "contenido", "cont_raros", "cont_raros+tags", "cont_tags", "svd", "hibrido", "hibrido_c3")}
    for b in range(0, len(eval_users), 100):
        us = eval_users[b:b + 100]
        sc, Ru = scores(us)
        r, c = Ru.nonzero()
        tgt = np.array([held[u] for u in us])
        for m, S in sc.items():
            S = S.copy(); S[r, c] = -np.inf               # no recomendar lo ya visto
            tv = S[np.arange(len(us)), tgt]
            rank = (S > tv[:, None]).sum(1)               # posicion 0-based del item oculto
            for k in K:
                res[m][f"R@{k}"] += (rank < k).sum()
            res[m]["NDCG@10"] += np.where(rank < 10, 1 / np.log2(rank + 2), 0).sum()
            neg = rng.integers(0, n_i, (len(us), 99))     # carta chica: 1 plato oculto + 99 al azar
            ns = np.take_along_axis(S, neg, 1)
            res[m]["HR@10/100"] += ((ns > tv[:, None]).sum(1) < 10).sum()
    n = len(eval_users)
    return pd.DataFrame(res).T / n

tab = evaluar()
print(f"\nEvaluacion sobre {len(eval_users)} usuarios (ranking contra {n_i} recetas):")
print(tab.round(4).to_string())
tab.to_csv("modelo_resultados.csv")

# --- exportacion para el backend (modelo de contenido: sirve a platos nuevos) ----------
import os
os.makedirs("modelo", exist_ok=True)
json.dump({"ingredientes": {int(i): ingr[i] for i in range(n_ingr) if i in ingr},
           "idf": {int(i): round(float(idf[i]), 4) for i in range(n_ingr) if i in ingr}},
          open("modelo/vectorizador_ingredientes.json", "w"), ensure_ascii=False)
print("exportado modelo/vectorizador_ingredientes.json")
