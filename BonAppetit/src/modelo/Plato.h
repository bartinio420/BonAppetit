#pragma once
#include <memory>
#include <set>
#include <string>
#include <vector>

// Datos comunes de cualquier plato del menu (se usa para construirlos).
struct DatosPlato {
    int id = 0;
    std::string nombre;
    std::string descripcion;
    int precio = 0;          // en pesos chilenos
    bool vegetariano = false;
    bool sinGluten = false;
    int picante = 0;         // 0 = nada, 3 = muy picante
    bool disponible = true;
    std::set<int> alergenos;  // ids de los alergenos que contiene
    int validadoPor = 0;      // id del usuario de Cocina que valido la informacion; 0 = sin validar
    std::string validadoPorNombre;  // para mostrarlo en la pantalla de Cocina
    std::string validadoEn;         // fecha y hora de la validacion
};

// Clase base abstracta: no se puede crear un "Plato" a secas,
// siempre es una Entrada, un Fondo, un Postre o una Bebida.
class Plato {
public:
    explicit Plato(const DatosPlato& datos);
    virtual ~Plato() = default;

    // Metodos polimorficos: cada tipo de plato responde distinto.
    virtual std::string categoria() const = 0;
    virtual int minutosPreparacion() const = 0;

    int id() const { return datos_.id; }
    const std::string& nombre() const { return datos_.nombre; }
    const std::string& descripcion() const { return datos_.descripcion; }
    int precio() const { return datos_.precio; }
    bool esVegetariano() const { return datos_.vegetariano; }
    bool esSinGluten() const { return datos_.sinGluten; }
    int picante() const { return datos_.picante; }
    bool estaDisponible() const { return datos_.disponible; }

    const std::set<int>& alergenos() const { return datos_.alergenos; }

    bool estaValidado() const { return datos_.validadoPor != 0; }  // un plato sin validar nunca se recomienda
    const std::string& validadoPorNombre() const { return datos_.validadoPorNombre; }
    const std::string& validadoEn() const { return datos_.validadoEn; }

    void setAlergenos(std::set<int> alergenos) { datos_.alergenos = std::move(alergenos); }

private:
    DatosPlato datos_;
};

class Entrada : public Plato {
public:
    using Plato::Plato;
    std::string categoria() const override { return "Entrada"; }
    int minutosPreparacion() const override { return 10; }
};

class Fondo : public Plato {
public:
    using Plato::Plato;
    std::string categoria() const override { return "Fondo"; }
    int minutosPreparacion() const override { return 20; }
};

class Postre : public Plato {
public:
    using Plato::Plato;
    std::string categoria() const override { return "Postre"; }
    int minutosPreparacion() const override { return 8; }
};

class Bebida : public Plato {
public:
    using Plato::Plato;
    std::string categoria() const override { return "Bebida"; }
    int minutosPreparacion() const override { return 3; }
};

// Factory Method: decide que subclase crear segun la categoria guardada en la BD.
class FabricaPlatos {
public:
    static std::unique_ptr<Plato> crear(const std::string& categoria, const DatosPlato& datos);
};
