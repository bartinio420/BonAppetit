INSERT INTO locales (nombre, tipo, direccion) VALUES
    ('Bon Appetit Centro', 'Restaurante', 'Baquedano 1020, Iquique'),
    ('Bon Appetit Cavancha', 'Food truck', 'Playa Cavancha, Iquique');

INSERT INTO mesas (local_id, numero, capacidad) VALUES
    (1, 1, 2), (1, 2, 2), (1, 3, 4), (1, 4, 4),
    (1, 5, 4), (1, 6, 6), (1, 7, 6), (1, 8, 8);

INSERT INTO platos (nombre, descripcion, categoria, precio, vegetariano, sin_gluten, picante) VALUES
    ('Empanadas de queso', 'Tres empanadas fritas de queso', 'Entrada', 4500, 1, 0, 0),
    ('Ceviche de reineta', 'Con cebolla morada, cilantro y ají', 'Entrada', 7900, 0, 1, 2),
    ('Ensalada chilena', 'Tomate, cebolla y cilantro', 'Entrada', 3500, 1, 1, 0),
    ('Lomo a lo pobre', 'Lomo, papas fritas, cebolla y huevo', 'Fondo', 12900, 0, 1, 0),
    ('Pastel de choclo', 'Receta de la casa, al horno', 'Fondo', 9800, 0, 1, 0),
    ('Hamburguesa Bon Appetit', 'Carne de vacuno, queso y salsa de la casa', 'Fondo', 8900, 0, 0, 1),
    ('Completo italiano', 'Palta, tomate y mayonesa', 'Fondo', 3900, 0, 0, 0),
    ('Tacos de porotos negros', 'Con pebre picante y palta', 'Fondo', 7500, 1, 1, 3),
    ('Risotto de champiñones', 'Arroz cremoso con champiñones', 'Fondo', 9200, 1, 1, 0),
    ('Leche asada', 'Postre tradicional', 'Postre', 3200, 1, 1, 0),
    ('Brownie con helado', 'Brownie tibio con helado de vainilla', 'Postre', 4200, 1, 0, 0),
    ('Jugo natural', 'Mango, frutilla o maracuyá', 'Bebida', 2800, 1, 1, 0),
    ('Limonada menta jengibre', 'Vaso de 500 cc', 'Bebida', 2900, 1, 1, 0),
    ('Bebida en lata', '350 cc', 'Bebida', 1800, 1, 1, 0);

-- Matriz de ejemplo: debe validarla el Encargado de Cocina antes de usarse con clientes reales.
INSERT INTO plato_alergenos (plato_id, alergeno_id) VALUES
    (1, 2), (1, 3), (2, 6), (4, 5), (5, 2), (5, 5), (6, 2), (6, 3), (6, 5), (7, 3), (7, 5),
    (8, 7), (9, 2), (10, 2), (10, 5), (11, 2), (11, 3), (11, 5), (11, 8);
