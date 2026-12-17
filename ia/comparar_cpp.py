"""Comprueba que el modelo BPR en C++ da lo mismo que la referencia en Python (recomendar.py), con la carta real.
Uso: .venv\\Scripts\\python -I comparar_cpp.py [ruta de BonAppetit.exe]     (necesita MySQL encendido; solo lee)
"""
import json, os, subprocess, sys
import numpy as np

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, AQUI)                                          # python -I no incluye la carpeta del script
import recomendar as R

exe = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.join(AQUI, "..", "BonAppetit", "BonAppetit.exe")
salida = json.loads(subprocess.run([exe, "vectores"], input=b"", capture_output=True, cwd=os.path.dirname(exe)).stdout)
assert salida["ok"], salida
m = R.cargar(os.path.join(AQUI, "modelo"))
conocidos = set(m["ing_col"]) | set(m["tag_col"])
peor, qs = 0.0, []
for p in salida["carta"]:
    assert set(p["ingredientes"]) | set(p["etiquetas"]) <= conocidos, f"nombre que el modelo no conoce en {p['plato']}"
    esperado = R.vector_modelo(m, p["ingredientes"], p["etiquetas"])
    obtenido = np.array(p["vector"] or np.zeros(len(esperado)))
    peor = max(peor, float(np.abs(obtenido - esperado).max())); qs.append((esperado, obtenido))
    print(f"{p['plato']:<28}{', '.join(p['ingredientes']) or '-'}  |  {', '.join(p['etiquetas'])}")
py, cpp = (np.array([q[i] for q in qs]) for i in (0, 1))
puntajes = float(np.abs(py @ py.T - cpp @ cpp.T).max())
print(f"\n{len(qs)} platos. Diferencia maxima: vectores {peor:.1e}, puntajes {puntajes:.1e}")
assert peor < 1e-5 and puntajes < 1e-4, "C++ y Python NO coinciden"
print("OK: C++ y Python coinciden")
