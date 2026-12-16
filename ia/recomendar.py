"""Inferencia del recomendador BPR-contenido usando SOLO los archivos exportados (modelo/W.f32 + modelo/modelo_bpr.json).
Es la referencia para portar a C++: un plato nuevo -> vector de caracteristicas -> q = f @ W; cliente = promedio de q de sus platos.

    m = cargar("modelo")
    ranking = recomendar(m, carta, gustos=["Lasagna"], alergias={"leche"})
    carta = {"Nombre del plato": (["ingrediente en ingles", ...], ["etiqueta", ...])}
"""
import json, os, sys
import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))   # python -I no incluye la carpeta del script
from alergenos import alergenos_de


def cargar(carpeta):
    meta = json.load(open(os.path.join(carpeta, "modelo_bpr.json"), encoding="utf-8"))
    d_ing, d_tag, k = meta["dim_ingredientes"], meta["dim_etiquetas"], meta["k"]
    W = np.fromfile(os.path.join(carpeta, "W.f32"), dtype="<f4").reshape(d_ing + d_tag, k)
    ing = meta["ingredientes"]
    return {"W": W, "d_ing": d_ing, "d_tag": d_tag, "peso_tags": meta["peso_etiquetas"],
            "ing_col": {x["nombre"]: j for j, x in enumerate(ing)},
            "ing_w": np.array([x["idf"] if x["raro"] else 0.0 for x in ing], np.float32),   # 0 = ingrediente ubicuo, se ignora
            "tag_col": {x["nombre"]: j for j, x in enumerate(meta["etiquetas"])},
            "tag_w": np.array([x["idf"] for x in meta["etiquetas"]], np.float32)}


def _l2(v):
    n = np.linalg.norm(v)
    return v / n if n > 0 else v


def vector_plato(m, ingredientes, etiquetas=()):
    """Mismas caracteristicas que en el entrenamiento: [ingredientes raros*idf (L2) | 0.7 * etiquetas*idf (L2)] y L2 global."""
    a = np.zeros(m["d_ing"], np.float32)
    for n in ingredientes:
        j = m["ing_col"].get(n.strip().lower())
        if j is not None:
            a[j] = m["ing_w"][j]
    b = np.zeros(m["d_tag"], np.float32)
    for n in etiquetas:
        j = m["tag_col"].get(n.strip().lower())
        if j is not None:
            b[j] = m["tag_w"][j]
    return _l2(np.concatenate([_l2(a), m["peso_tags"] * _l2(b)]))


def vector_modelo(m, ingredientes, etiquetas=()):
    return vector_plato(m, ingredientes, etiquetas) @ m["W"]          # q del plato (k dims)


def recomendar(m, carta, gustos, alergias=frozenset(), top=10):
    """carta: {nombre: (ingredientes, etiquetas)}; gustos: nombres de platos de la carta que le gustan a la persona.
    1) filtro DURO de alergenos (reglas), 2) ranking BPR por similitud con el perfil. Devuelve [(nombre, puntaje)]."""
    q = {n: vector_modelo(m, ings, tags) for n, (ings, tags) in carta.items()}
    p = np.mean([q[n] for n in gustos if n in q], axis=0)               # perfil del cliente nuevo = promedio
    seguros = [n for n, (ings, _) in carta.items() if not (alergenos_de(" ; ".join(ings)) & set(alergias)) and n not in gustos]
    return sorted(((n, float(p @ q[n])) for n in seguros), key=lambda t: -t[1])[:top]


if __name__ == "__main__":
    m = cargar(sys.argv[1] if len(sys.argv) > 1 else "modelo")
    carta = {"Pasta con pollo": (["spaghetti", "chicken breast", "garlic", "parmesan cheese", "olive oil"], ["italian"]),
             "Ensalada de lentejas": (["lentils", "carrot", "cumin", "lemon juice", "olive oil"], ["vegetarian"]),
             "Torta de chocolate": (["chocolate", "flour", "butter", "egg", "sugar"], ["desserts"]),
             "Camarones al ajillo": (["shrimp", "garlic", "olive oil", "lemon juice"], []),
             "Pollo asado": (["chicken breast", "garlic", "rosemary", "olive oil"], [])}
    print("Le gusta 'Pasta con pollo'; alergia a leche:")
    for n, s in recomendar(m, carta, ["Pasta con pollo"], {"leche"}): print(f"  {s:+.3f}  {n}")
