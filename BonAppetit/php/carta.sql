INSERT INTO plato_locales (plato_id, local_id)
        SELECT p.id, l.id FROM platos p JOIN locales l ON l.tipo = 'Restaurante'
        WHERE p.nombre IN ('Empanadas de queso', 'Ceviche de reineta', 'Ensalada chilena', 'Lomo a lo pobre',
            'Pastel de choclo', 'Risotto de champiñones', 'Leche asada', 'Brownie con helado',
            'Jugo natural', 'Limonada menta jengibre', 'Bebida en lata');
    INSERT INTO plato_locales (plato_id, local_id)
        SELECT p.id, l.id FROM platos p JOIN locales l ON l.tipo = 'Food truck'
        WHERE p.nombre IN ('Empanadas de queso', 'Hamburguesa Bon Appetit', 'Completo italiano',
            'Tacos de porotos negros', 'Brownie con helado', 'Limonada menta jengibre', 'Bebida en lata');
