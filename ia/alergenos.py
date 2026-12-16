"""Filtro de alergenos por reglas (NO aprendido). Criterio conservador: ante la duda, se marca.

Uso como libreria:  from alergenos import alergenos_de;  alergenos_de("harina de trigo") -> {"gluten"}
Uso como script:    python -I alergenos.py   (clasifica los 8023 ingredientes de Food.com, corre autopruebas,
                    escribe ingrediente_alergeno.csv y revision_pendiente.csv para el Encargado de Cocina)
"""
import re, sys
import pandas as pd

# 14 alergenos de declaracion obligatoria (UE); palabras clave en ingles y espanol.
REGLAS = {
    "gluten": "wheat flour flmy bread breadcrumb crumb pasta noodle spaghetti macaroni lasagna lasagne penne fettuccine "
              "linguine ravioli tortellini orzo couscous semolina bulgur farro spelt kamut barley rye oat malt seitan "
              "cracker biscuit cookie cake pastry pie crust pizza dough phyllo filo tortilla pita bagel bun roll croissant "
              "pretzel panko beer ale stout soy sauce teriyaki hoisin wonton dumpling cereal granola graham ladyfinger "
              "bisquick trigo harina pan pastas fideo fideos cebada centeno avena galleta galletas masa empanada cerveza "
              "sopaipilla sopaipillas pastel torta gluten espelta semola kamut".split(),
    "crustaceos": "shrimp prawn crab lobster crawfish crayfish langoustine krill crustacean camaron camarones gamba gambas "
                  "cangrejo langosta langostino langostinos jaiba centolla crustaceo crustaceos marisco mariscos".split(),
    "huevo": "egg mayonnaise mayo meringue aioli custard eggnog albumin albumen lysozyme ovalbumin huevo huevos mayonesa "
            "merengue clara yema ovoalbumina albumina".split(),
    "pescado": "fish salmon tuna cod haddock halibut trout tilapia sardine anchovy anchovies mackerel bass snapper herring "
               "catfish swordfish mahi pollock flounder sole perch pike eel caviar roe worcestershire surimi bonito dashi "
               "pescado surimi salmon atun merluza reineta congrio jurel sardina anchoa anchoas corvina lenguado bacalao".split(),
    "mani": "peanut groundnut mani cacahuate cacahuete".split(),
    "soya": "soy soya soja soybean soybeans tofu edamame miso tempeh tamari shoyu".split(),
    "leche": "milk butter cream cheese yogurt yoghurt whey casein ghee curd kefir ricotta mascarpone parmesan mozzarella "
             "cheddar feta brie gouda paneer buttermilk lactose queso quesos leche mantequilla crema yogur manjar "
             "nata chocolate caramel toffee fudge pudding frosting icing alfredo ranch caseinate lactalbumin lactoglobulin "
             "dairy lacteo lacteos lactosuero caseinato".split(),
    "frutos_secos": "almond walnut pecan cashew pistachio hazelnut filbert macadamia chestnut praline marzipan nutella "
                    "nut nuts amaretto frangelico gianduja nougat pesto almendra almendras nuez nueces avellana avellanas "
                    "pistacho pistachos castana castanas merken anacardo anacardos cacahuete".split(),
    "apio": "celery celeriac apio".split(),
    "mostaza": "mustard mostaza".split(),
    "sesamo": "sesame tahini halva halvah hummus gomashio sesamo ajonjoli".split(),
    "sulfitos": "wine sherry vermouth marsala champagne prosecco sulfite sulphite raisin sultana vinegar balsamic vino "
                "vinagre pasas orejones metabisulfite metabisulphite bisulfite bisulphite sulfur dioxide sulphur dioxide "
                "dioxido de azufre anhidrido sulfuroso sulfitos".split(),
    "altramuz": "lupin lupine altramuz altramuces lupino".split(),
    "moluscos": "clam mussel oyster scallop squid calamari octopus snail escargot abalone whelk cuttlefish almeja almejas "
                "mejillon mejillones ostra ostras calamar pulpo caracol loco choro choritos machas molusco moluscos cefalopodo "
                "cefalopodos marisco mariscos".split(),
}
# Frases donde la palabra clave NO implica el alergeno (se reemplaza por otra palabra); cada una conserva el alergeno real.
EXCEPCIONES = {
    "coconut milk": "coconut", "coconut cream": "coconut", "almond milk": "almond", "soy milk": "soy", "soymilk": "soy",
    "rice milk": "rice", "oat milk": "oat", "peanut butter": "peanut", "almond butter": "almond", "cashew butter": "cashew",
    "cocoa butter": "cocoa", "nut butter": "nut", "apple butter": "apple", "butter bean": "bean", "butter beans": "bean",
    "cream of tartar": "tartar", "root beer": "soda", "eggplant": "aubergine", "leche de coco": "coco",
    "crema de coco": "coco", "mantequilla de mani": "mani", "pan de pascua": "pascua",
}
_PAT = {a: re.compile(r"\b(?:" + "|".join(sorted(map(re.escape, ws), key=len, reverse=True)) + r")(?:s|es)?\b")
        for a, ws in REGLAS.items()}


def _norm(t):
    t = re.sub(r"[_*]", " ", t.lower())   # OFF marca alergenos con _guiones_ y *asteriscos*: rompian el limite de palabra
    for a, b in zip("áéíóúñü", "aeiounu"):
        t = t.replace(a, b)
    for k, v in EXCEPCIONES.items():
        t = t.replace(k, v)
    return t


def alergenos_de(texto):
    """Conjunto de alergenos posibles en un ingrediente o plato."""
    t = _norm(texto)
    return {a for a, p in _PAT.items() if p.search(t)}


# Casos que DEBEN marcarse (autoprueba de falsos negativos) y casos que NO.
DEBE = [("all-purpose flour", "gluten"), ("flmy", "gluten"), ("whole wheat bread", "gluten"), ("spaghetti", "gluten"),
        ("soy sauce", "gluten"), ("soy sauce", "soya"), ("beer", "gluten"), ("shrimp", "crustaceos"), ("lobster tail", "crustaceos"),
        ("eggs", "huevo"), ("egg yolk", "huevo"), ("mayonnaise", "huevo"), ("salmon fillet", "pescado"), ("anchovies", "pescado"),
        ("worcestershire sauce", "pescado"), ("peanut butter", "mani"), ("peanut oil", "mani"), ("tofu", "soya"), ("miso", "soya"),
        ("milk", "leche"), ("butter", "leche"), ("buttermilk", "leche"), ("parmesan cheese", "leche"), ("heavy cream", "leche"),
        ("almonds", "frutos_secos"), ("almond milk", "frutos_secos"), ("walnuts", "frutos_secos"), ("pecan", "frutos_secos"),
        ("pine nuts", "frutos_secos"), ("pesto", "frutos_secos"), ("celery", "apio"), ("dijon mustard", "mostaza"),
        ("sesame seeds", "sesamo"), ("tahini", "sesamo"), ("hummus", "sesamo"), ("red wine", "sulfitos"), ("balsamic vinegar", "sulfitos"),
        ("raisins", "sulfitos"), ("lupin flour", "altramuz"), ("clams", "moluscos"), ("mussels", "moluscos"), ("oyster sauce", "moluscos"),
        ("calamari", "moluscos"), ("leche condensada", "leche"), ("harina de trigo", "gluten"), ("huevos", "huevo"), ("camarones", "crustaceos"),
        ("maní", "mani"), ("nueces", "frutos_secos"), ("salsa de soya", "soya"), ("jurel", "pescado"), ("choritos", "moluscos"),
        ("mantequilla", "leche"), ("sésamo", "sesamo"), ("vino tinto", "sulfitos"), ("queso", "leche"),
        ("soybean lecithin", "soya"), ("sodium caseinate", "leche"), ("sodium metabisulfite", "sulfitos"),
        ("_soja_ y _almendras_", "soya"), ("_almendras_", "frutos_secos"), ("Altramuces, agua", "altramuz"),
        ("Fideos de _espelta_", "gluten"), ("_anacardos_", "frutos_secos"), ("Cacahuetes*", "mani")]
NO = [("buckwheat", "gluten"), ("eggplant", "huevo"), ("coconut milk", "leche"), ("peanut butter", "leche"),
      ("nutmeg", "frutos_secos"), ("butternut squash", "frutos_secos"), ("root beer", "gluten"), ("cream of tartar", "leche"),
      ("berenjena", "huevo"), ("leche de coco", "leche")]


def autoprueba():
    mal = [(t, a) for t, a in DEBE if a not in alergenos_de(t)] + [(t, a) for t, a in NO if a in alergenos_de(t)]
    assert not mal, f"autoprueba fallida: {mal}"
    print(f"autoprueba OK: {len(DEBE)} casos obligatorios, {len(NO)} falsos positivos evitados")


# Ingredientes procesados/compuestos sin alergeno detectado: pueden ocultar alergenos -> los revisa el Encargado de Cocina.
SOSPECHOSOS = re.compile(r"\b(mix|sauce|dressing|paste|seasoning|soup|broth|bouillon|stock|spread|filling|gravy|sausage|hot dog|"
                         r"marinade|flavoring|extract|curry|ketchup|jam|syrup|candy|chip|bar|powder|substitute|margarine|"
                         r"salsa|aderezo|embutido|salchicha|longaniza|caldo|sopa|relleno|mermelada|jarabe|margarina)\b")

if __name__ == "__main__":
    autoprueba()
    m = pd.read_csv("datos_foodcom/ingr_map.csv")
    nombres = m.groupby("id").agg(nombre=("replaced", "first"), crudos=("raw_ingr", lambda s: " | ".join(s.astype(str))))
    filas = []
    for i, r in nombres.iterrows():
        a = alergenos_de(r.nombre) | alergenos_de(r.crudos)         # tambien el texto original (p.ej. 'flmy' vs 'flour')
        filas.append((i, r.nombre, ";".join(sorted(a))))
    df = pd.DataFrame(filas, columns=["id", "ingrediente", "alergenos"])
    df.to_csv("ingrediente_alergeno.csv", index=False)
    sus = df[(df.alergenos == "") & df.ingrediente.str.contains(SOSPECHOSOS)]
    sus.to_csv("revision_pendiente.csv", index=False)
    print(f"{len(df)} ingredientes; con algun alergeno: {(df.alergenos != '').sum()}; sin alergeno: {(df.alergenos == '').sum()}")
    print("por alergeno:", {a: int(df.alergenos.str.contains(a).sum()) for a in REGLAS})
    print(f"para revision manual (procesados sin alergeno detectado): {len(sus)}")
