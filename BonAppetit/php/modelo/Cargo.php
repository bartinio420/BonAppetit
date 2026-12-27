<?php
// Cargo de un funcionario (clase abstracta). Cada cargo decide que puede hacer.
abstract class Cargo
{
    abstract public function nombre(): string;
    abstract public function descripcion(): string;  // a que funciones tiene acceso
    public function puedeGestionarPersonal(): bool { return false; }
    public function puedeVerAuditoria(): bool { return false; }
    public function puedeExportar(): bool { return false; }
    public function puedeEntrenar(): bool { return false; }          // reentrenar el modelo de IA
    public function puedeAdministrarMenu(): bool { return false; }   // crear, editar y dar de baja platos
    public function puedeValidarAlergenos(): bool { return false; }  // solo cocina valida los alergenos
    public function puedeCrearPedidos(): bool { return true; }       // todos menos cocina
    public function puedeAvanzarPedidos(): bool { return false; }    // solo cocina
    public function puedeCobrar(): bool { return false; }            // cobrar pedidos y ver las ventas del dia
    public function paginaInicio(): string { return 'pedidos.html'; }

    /** Lo que este cargo puede hacer, para dibujar el menu y los botones. Los permisos reales los revisa Autorizacion en cada accion. */
    public function permisos(): array
    {
        return ['puedeGestionar' => $this->puedeGestionarPersonal(), 'puedeAuditar' => $this->puedeVerAuditoria(),
                'puedeValidarAlergenos' => $this->puedeValidarAlergenos(),
                'puedeCrearPedidos' => $this->puedeCrearPedidos(), 'puedeAvanzarPedidos' => $this->puedeAvanzarPedidos(),
                'puedeCobrar' => $this->puedeCobrar()];
    }

    /** Fabrica: la subclase que corresponde al nombre guardado en la base de datos. */
    public static function crear(string $nombre): self
    {
        foreach (self::todos() as $cargo) {
            if ($cargo->nombre() === $nombre) {
                return $cargo;
            }
        }
        throw new InvalidArgumentException("Cargo desconocido: $nombre");
    }

    /** @return Cargo[] */
    public static function todos(): array
    {
        return [new Administrador, new JefeDeLocal, new Garzon, new Cocina, new Cajero, new OperadorFoodTruck, new RecursosHumanos];
    }
}

final class Administrador extends Cargo
{
    public function nombre(): string { return 'Administrador'; }
    public function descripcion(): string { return 'Todo el sistema: reportes, auditoría y solicitudes de clientes.'; }
    public function puedeGestionarPersonal(): bool { return true; }
    public function puedeVerAuditoria(): bool { return true; }
    public function puedeExportar(): bool { return true; }
    public function puedeEntrenar(): bool { return true; }
    public function puedeAdministrarMenu(): bool { return true; }
    public function puedeCobrar(): bool { return true; }
}

final class RecursosHumanos extends Cargo
{
    public function nombre(): string { return 'Recursos Humanos'; }
    public function descripcion(): string { return 'Registro y solicitudes de cambio del personal.'; }
    public function puedeGestionarPersonal(): bool { return true; }
}

final class JefeDeLocal extends Cargo
{
    public function nombre(): string { return 'Jefe de local'; }
    public function descripcion(): string { return 'Pedidos, mesas, inventario y reporte de ventas.'; }
}

final class Garzon extends Cargo
{
    public function nombre(): string { return 'Garzón'; }
    public function descripcion(): string { return 'Toma de pedidos y gestión de mesas.'; }
}

final class Cocina extends Cargo
{
    public function nombre(): string { return 'Cocina'; }
    public function descripcion(): string { return 'Validación de alérgenos de los platos, pantalla de cocina.'; }
    public function puedeValidarAlergenos(): bool { return true; }
    public function puedeCrearPedidos(): bool { return false; }
    public function puedeAvanzarPedidos(): bool { return true; }
    public function paginaInicio(): string { return 'cocina.html'; }
}

final class Cajero extends Cargo
{
    public function nombre(): string { return 'Cajero'; }
    public function descripcion(): string { return 'Cobro de pedidos y ventas del turno.'; }
    public function puedeCobrar(): bool { return true; }
    public function paginaInicio(): string { return 'caja.html'; }
}

final class OperadorFoodTruck extends Cargo
{
    public function nombre(): string { return 'Operador de food truck'; }
    public function descripcion(): string { return 'Pedidos y stock del food truck.'; }
}
