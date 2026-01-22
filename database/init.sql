-- Тестовый пользователь admin (пароль: admin123)
-- salt: testsalt123, hash = SHA256(admin123 + testsalt123)
INSERT INTO users (last_name, first_name, middle_name, password_hash, salt, role) VALUES 
('Админов', 'Админ', 'Админович', 'e5f6b8c1d2a3f4e5b6c7d8e9f0a1b2c3d4e5f6a7b8c9d0e1f2a3b4c5d6e7f8a9', 'testsalt123', 'admin');

INSERT INTO assets (name, type, ip_address, location, status) VALUES
('Сервер БД', 'server', '192.168.1.10', 'Серверная 1', 'active'),
('Веб-сервер', 'server', '192.168.1.11', 'Серверная 1', 'active'),
('Рабочая станция HR-01', 'workstation', '192.168.1.100', 'Офис HR', 'active'),
('Файловый сервер', 'server', '192.168.1.12', 'Серверная 1', 'active'),
('Маршрутизатор', 'network', '192.168.1.1', 'Серверная 1', 'active');

INSERT INTO incidents (title, description, severity, status, created_by, asset_id) VALUES
('Подозрительная активность', 'Обнаружены множественные попытки входа', 'high', 'open', 1, 1),
('Обновление антивируса', 'Требуется обновление на серверах', 'medium', 'in_progress', 1, 2),
('Фишинговое письмо', 'Сотрудник получил подозрительное письмо', 'low', 'resolved', 1, NULL);
