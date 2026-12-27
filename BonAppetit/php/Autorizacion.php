<?php
// Quien puede hacer que: devuelve al usuario si cumple, o lanza 401 (cuenta inactiva) / 403 (sin permiso).
// La regla la responde su Cargo; aqui se revisa para todos los controladores, en un solo lugar.
final class Autorizacion
{
    public function __construct(private RepositorioUsuarios $usuarios) {}

    public function activo(int $uid): Usuario
    {
        return $this->usuarios->buscar($uid) ?? throw new ErrorApi('Su cuenta no está activa', 401);
    }

    public function personal(int $uid): Usuario
    {
        $u = $this->activo($uid);
        return $u->cargo() ? $u : throw new ErrorApi('Esta sección es solo para el personal', 403);
    }

    public function gestion(int $uid): Usuario
    {
        $u = $this->activo($uid);
        return $u->cargo()?->puedeGestionarPersonal() ? $u : throw new ErrorApi('No tiene permiso para administrar al personal', 403);
    }

    public function auditor(int $uid): Usuario
    {
        $u = $this->activo($uid);
        return $u->cargo()?->puedeVerAuditoria() ? $u : throw new ErrorApi('Solo el administrador puede ver la auditoría', 403);
    }

    public function exportacion(int $uid): Usuario
    {
        $u = $this->activo($uid);
        return $u->cargo()?->puedeExportar() ? $u : throw new ErrorApi('Solo el Administrador puede exportar datos', 403);
    }

    public function entrenador(int $uid): Usuario
    {
        $u = $this->activo($uid);
        return $u->cargo()?->puedeEntrenar() ? $u : throw new ErrorApi('Solo el Administrador puede entrenar el modelo', 403);
    }

    public function menu(int $uid): Usuario
    {
        $u = $this->activo($uid);
        return $u->cargo()?->puedeAdministrarMenu() ? $u : throw new ErrorApi('Solo el Administrador puede modificar el menú', 403);
    }

    public function cocina(int $uid): Usuario
    {
        $u = $this->activo($uid);
        return $u->cargo()?->puedeValidarAlergenos() ? $u : throw new ErrorApi('Solo Cocina puede validar los alérgenos', 403);
    }

    public function pedidos(int $uid): Usuario
    {
        $u = $this->activo($uid);
        return $u->cargo()?->puedeCrearPedidos() ? $u : throw new ErrorApi('No tiene permiso para crear pedidos', 403);
    }

    public function caja(int $uid): Usuario
    {
        $u = $this->activo($uid);
        return $u->cargo()?->puedeCobrar() ? $u : throw new ErrorApi('Solo el Cajero puede cobrar los pedidos', 403);
    }

    public function avance(int $uid): Usuario
    {
        $u = $this->activo($uid);
        return $u->cargo()?->puedeAvanzarPedidos() ? $u : throw new ErrorApi('Solo Cocina puede avanzar los pedidos', 403);
    }
}
