#include "RepositorioPerfiles.h"

#include "BaseDatos.h"

Preferencias RepositorioPerfiles::cargar(int usuarioId) {
    Preferencias p;
    p.usuarioId = usuarioId;

    Consulta pref("SELECT vegetariano, sin_gluten, picante_maximo, presupuesto "
                  "FROM usuario_preferencias WHERE usuario_id = ?");
    pref.enlazar(1, usuarioId);
    if (pref.siguiente()) {
        p.vegetariano = pref.entero(0) != 0;
        p.sinGluten = pref.entero(1) != 0;
        p.picanteMaximo = pref.entero(2);
        p.presupuesto = pref.entero(3);
    }

    Consulta alergias("SELECT alergeno_id FROM usuario_alergias WHERE usuario_id = ?");
    alergias.enlazar(1, usuarioId);
    while (alergias.siguiente()) p.alergias.insert(alergias.entero(0));
    return p;
}
