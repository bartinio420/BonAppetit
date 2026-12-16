"""Valida alergenos.py contra Open Food Facts: de los alergenos DECLARADOS por el producto, cuantos detectan las reglas
leyendo solo el texto de ingredientes. Lo que importa es el recall (falsos negativos).  Uso: python -I validar_off.py
"""
import collections, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # -I no incluye la carpeta del script
import pandas as pd
from alergenos import alergenos_de

TAG = {"en:gluten": "gluten", "en:crustaceans": "crustaceos", "en:eggs": "huevo", "en:fish": "pescado", "en:peanuts": "mani",
       "en:soybeans": "soya", "en:milk": "leche", "en:nuts": "frutos_secos", "en:celery": "apio", "en:mustard": "mostaza",
       "en:sesame-seeds": "sesamo", "en:sulphur-dioxide-and-sulphites": "sulfitos", "en:lupin": "altramuz", "en:molluscs": "moluscos"}
GRUPOS = {"es (Chile/Espana)": {"en:chile", "en:spain"}, "en (EEUU/Reino Unido)": {"en:united-states", "en:united-kingdom"}}

import re
ES = re.compile(r"\b(agua|sal|harina|az.car|aceite|leche|huevo)\b")
OTRO = re.compile(r"\b(farine|lait|sucre|huile|eau|wasser|zucker|mehl|acqua|farinha|llet|aigua)\b")
tp = collections.defaultdict(collections.Counter)      # grupo -> alergeno -> detectados
fn = collections.defaultdict(collections.Counter)      # grupo -> alergeno -> no detectados (FALSOS NEGATIVOS)
fp = collections.defaultdict(collections.Counter)      # reglas marcan pero el producto no lo declara
n_prod = collections.Counter()
misses = []
cols = ["code", "product_name", "countries_tags", "ingredients_text", "allergens"]
for ch in pd.read_csv("datos_openfoodfacts/en.openfoodfacts.org.products.csv.gz", sep="\t", usecols=cols, chunksize=200_000,
                      dtype=str, on_bad_lines="skip", low_memory=False):
    ch = ch.dropna(subset=["ingredients_text", "countries_tags"])
    ch = ch[ch.ingredients_text.str.len() > 15]
    for code, nombre, ctr, ing, al in zip(ch.code, ch.product_name, ch.countries_tags, ch.ingredients_text, ch.allergens.fillna("")):
        paises = set(ctr.split(","))
        for g, ps in GRUPOS.items():
            if paises & ps:
                break
        else:
            continue
        if g.startswith("es") and not (ES.search(ing.lower()) and not OTRO.search(ing.lower())):
            continue                      # solo textos en espanol: las reglas no cubren frances/aleman/etc.
        decl = {TAG[t] for t in al.lower().replace(" ", "").split(",") if t in TAG}
        det = alergenos_de(ing)
        n_prod[g] += 1
        for a in decl:
            (tp if a in det else fn)[g][a] += 1
            if a not in det and len(misses) < 4000:
                misses.append((g, a, code, nombre, ing[:300]))
        for a in det - decl:
            fp[g][a] += 1

filas = []
for g in GRUPOS:
    for a in sorted(set(TAG.values())):
        t, f = tp[g][a], fn[g][a]
        filas.append((g, a, t + f, t, f, round(t / (t + f), 4) if t + f else None, fp[g][a]))
res = pd.DataFrame(filas, columns=["grupo", "alergeno", "declarados", "detectados", "falsos_negativos", "recall", "marcados_de_mas"])
res.to_csv("validacion_off.csv", index=False)
pd.DataFrame(misses, columns=["grupo", "alergeno", "code", "producto", "ingredientes"]).to_csv("falsos_negativos_off.csv", index=False)
print(dict(n_prod)); print(res.to_string(index=False))
tot = res.groupby("grupo")[["declarados", "detectados", "falsos_negativos"]].sum()
tot["recall"] = (tot.detectados / tot.declarados).round(4); print(tot)
