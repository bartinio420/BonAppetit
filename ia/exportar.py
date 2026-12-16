"""Entrena el modelo FINAL (todos los usuarios y recetas) y lo exporta a modelo/.  Antes valida la ruta de exportacion:
con un modelo entrenado SIN los usuarios de prueba, comprueba que recomendar.py (solo archivos exportados) reproduce los
vectores del entrenamiento y mide HR@10/100 para clientes nuevos con platos NUEVOS.
Uso: .venv\\Scripts\\python -I exportar.py
"""
import json, os, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
# Reutiliza la preparacion de datos y la funcion entrenar() de bpr2.py (todo lo anterior a la Etapa 1), sin duplicar codigo.
_src = open("bpr2.py", encoding="utf-8").read().split("# =============== ETAPA 1")[0]
exec(compile(_src, "bpr2.py", "exec"), globals())
import recomendar as R

LAM, LAM_W, EPOCAS = 0.2, 0.001, 21           # elegidos por validacion en bpr2.py
ing_map = pd.read_csv(D + "ingr_map.csv").drop_duplicates("id").set_index("id")["replaced"]
assert ing_map.is_unique and len(ing_map) == n_ingr, "nombres de ingrediente no unicos: no se puede exportar por nombre"
tag_names = list(tvoc)                          # indice = columna de la matriz de etiquetas


def exportar(carpeta, W):
    os.makedirs(carpeta, exist_ok=True)
    np.ascontiguousarray(W, dtype="<f4").tofile(os.path.join(carpeta, "W.f32"))
    meta = {"descripcion": "BPR-contenido (Food.com). q_plato = vector_plato @ W ; perfil_cliente = promedio de q de sus platos; "
                           "puntaje = perfil . q_plato. Ingredientes y etiquetas en INGLES.",
            "k": int(W.shape[1]), "dim_ingredientes": int(d_ing), "dim_etiquetas": int(len(tvoc)), "peso_etiquetas": 0.7,
            "formato_W": "float32 little-endian, fila-mayor, forma (dim_ingredientes+dim_etiquetas, k)",
            "entrenamiento": {"lam": LAM, "lam_w": LAM_W, "epocas": EPOCAS, "negativos": "uniformes", "k": 64},
            "ingredientes": [{"nombre": ing_map[i], "idf": round(float(idf[i]), 5), "raro": bool(df_[i] < 0.05 * len(rec))}
                             for i in range(n_ingr)],
            "etiquetas": [{"nombre": t, "idf": round(float(tidf[j]), 5)} for j, t in enumerate(tag_names)]}
    json.dump(meta, open(os.path.join(carpeta, "modelo_bpr.json"), "w", encoding="utf-8"), ensure_ascii=False)


# ---------- 1) VALIDAR la ruta de exportacion con un modelo sin los usuarios de prueba ----------
ex = set(us_test.tolist())
print("entrenando modelo de validacion (sin usuarios de prueba)...", flush=True)
(_, _, Wv), _, _, _ = entrenar(tr_w[~tr_w.u.isin(ex)], LAM, LAM_W, epochs=EPOCAS, eval_every=999)
tmp = tempfile.mkdtemp(); exportar(tmp, Wv); m = R.cargar(tmp)

plato_ings = [[ing_map[i] for i in json.loads(s)] for s in rec["ingredient_ids"]]
plato_tags = [[t for t in l if t in tvoc] for l in tagl]
chk = rng.choice(n_i, 300, replace=False)
dif = max(float(np.abs(R.vector_plato(m, plato_ings[i], plato_tags[i]) - F[i].toarray().ravel()).max()) for i in chk)
print(f"[verificacion] max |vector_plato(nombres) - F entrenamiento| en 300 platos = {dif:.2e}", flush=True)
assert dif < 1e-4, "recomendar.py no reproduce las caracteristicas del entrenamiento"

hist = tr_w[tr_w.u.isin(ex)].sort_values(["u", "date"]).groupby("u")["item"].apply(lambda s: s.values)
us = np.array([u for u in us_test if u in hist.index and len(hist[u]) >= 3]); us = rng.choice(us, size=min(1000, len(us)), replace=False)
cand = candidatos(us, test_item, 3)
qcache = {}
def q(i):
    if i not in qcache: qcache[i] = R.vector_modelo(m, plato_ings[i], plato_tags[i])
    return qcache[i]
aciertos = 0
for r, u in enumerate(us):
    p = np.mean([q(i) for i in hist[u][:3]], axis=0)
    s = np.array([p @ q(i) for i in cand[r]])
    aciertos += (s[1:] > s[0]).sum() < 10
print(f"[verificacion] cliente nuevo + platos nuevos, solo archivos exportados, 3 platos declarados: HR@10/100 = {aciertos/len(us):.4f} "
      f"({len(us)} usuarios; azar 0.10)", flush=True)

# ---------- 2) MODELO FINAL con todos los datos ----------
print("entrenando modelo final (todos los usuarios y recetas)...", flush=True)
warm_idx = np.arange(n_i)                       # negativos de todo el catalogo
(_, _, Wf), _, _, _ = entrenar(it, LAM, LAM_W, epochs=EPOCAS, eval_every=999)
exportar("modelo", Wf)
print("exportado en modelo/: W.f32, modelo_bpr.json", {f: os.path.getsize("modelo/" + f) for f in ("W.f32", "modelo_bpr.json")})
