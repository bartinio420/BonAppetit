#pragma once
#include <memory>
#include <vector>

// Interfaz generica de acceso a datos. Cada entidad del modelo tiene
// su propio repositorio que la implementa con SQL.
template <typename T>
class Repositorio {
public:
    virtual ~Repositorio() = default;

    virtual std::vector<std::unique_ptr<T>> listar() = 0;
    virtual std::unique_ptr<T> buscar(int id) = 0;   // nullptr si no existe
    virtual void guardar(T& entidad) = 0;            // inserta si id == 0, si no actualiza
    virtual void eliminar(int id) = 0;
};
