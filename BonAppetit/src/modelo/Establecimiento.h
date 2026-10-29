#pragma once
#include <memory>
#include <stdexcept>
#include <string>

// Clase base abstracta para los locales de la cadena.
class Establecimiento {
public:
    Establecimiento(int id, std::string nombre, std::string direccion)
        : id_(id), nombre_(std::move(nombre)), direccion_(std::move(direccion)) {}
    virtual ~Establecimiento() = default;

    virtual std::string tipo() const = 0;
    virtual bool usaMesas() const = 0;

    int id() const { return id_; }
    const std::string& nombre() const { return nombre_; }
    const std::string& direccion() const { return direccion_; }
    void setId(int id) { id_ = id; }

private:
    int id_;
    std::string nombre_;
    std::string direccion_;
};

class Restaurante : public Establecimiento {
public:
    using Establecimiento::Establecimiento;
    std::string tipo() const override { return "Restaurante"; }
    bool usaMesas() const override { return true; }
};

// El food truck no tiene mesas: todos sus pedidos son para llevar.
class FoodTruck : public Establecimiento {
public:
    using Establecimiento::Establecimiento;
    std::string tipo() const override { return "Food truck"; }
    bool usaMesas() const override { return false; }
};

inline std::unique_ptr<Establecimiento> crearEstablecimiento(const std::string& tipo, int id,
                                                             const std::string& nombre,
                                                             const std::string& direccion) {
    if (tipo == "Restaurante") return std::make_unique<Restaurante>(id, nombre, direccion);
    if (tipo == "Food truck") return std::make_unique<FoodTruck>(id, nombre, direccion);
    throw std::invalid_argument("Tipo de local desconocido: " + tipo);
}
