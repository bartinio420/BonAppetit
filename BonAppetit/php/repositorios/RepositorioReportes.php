<?php
// Consultas de los datos que se pueden exportar.
final class RepositorioReportes extends Repositorio
{
    private const CONSULTAS = [  // tipo => [titulo, columnas, sql]
        'pedidos' => ['Pedidos', ['N°', 'Fecha', 'Código cliente', 'Cliente', 'Estado', 'Platos', 'Total'],
            "SELECT o.id, o.creado, o.cliente_id, o.cliente, o.estado,
                    GROUP_CONCAT(CONCAT(i.cantidad, ' x ', p.nombre) SEPARATOR '; '), SUM(i.cantidad * i.precio_unitario)
             FROM pedidos o LEFT JOIN pedido_items i ON i.pedido_id = o.id LEFT JOIN platos p ON p.id = i.plato_id
             GROUP BY o.id ORDER BY o.id DESC"],
        'calificaciones' => ['Calificaciones', ['Fecha', 'Cliente', 'Plato', 'Nota', 'Comentario'],
            'SELECT v.creado, u.nombre, p.nombre, v.calificacion, v.comentario
             FROM valoraciones v JOIN usuarios u ON u.id = v.usuario_id JOIN platos p ON p.id = v.plato_id ORDER BY v.creado DESC'],
        'platos' => ['Platos', ['N°', 'Plato', 'Categoría', 'Precio', 'Vegetariano', 'Sin gluten', 'Disponible'],
            "SELECT id, nombre, categoria, precio, IF(vegetariano, 'Sí', 'No'), IF(sin_gluten, 'Sí', 'No'), IF(disponible, 'Sí', 'No')
             FROM platos ORDER BY categoria, nombre"],
        'personal' => ['Personal', ['Nombres', 'Apellidos', 'RUT', 'Cargo', 'Correo', 'Teléfono', 'Activo'],
            "SELECT f.nombres, f.apellidos, f.rut, f.cargo, COALESCE(u.correo, ''), f.telefono, IF(f.activo, 'Sí', 'No')
             FROM funcionarios f JOIN usuarios u ON u.id = f.usuario_id ORDER BY f.apellidos"],
    ];

    /** null si el tipo no existe. */
    public function generar(string $tipo): ?Reporte
    {
        if (!isset(self::CONSULTAS[$tipo])) {
            return null;
        }
        [$titulo, $columnas, $sql] = self::CONSULTAS[$tipo];
        return new Reporte($titulo, $columnas, $this->bd->query($sql)->fetchAll(PDO::FETCH_NUM));
    }
}
