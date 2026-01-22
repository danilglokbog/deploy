# АРМ Информационной Безопасности - Полная документация

## Содержание

1. [Обзор проекта](#1-обзор-проекта)
2. [Архитектура системы](#2-архитектура-системы)
3. [База данных](#3-база-данных)
4. [Backend API](#4-backend-api)
5. [Frontend](#5-frontend)
6. [Безопасность](#6-безопасность)
7. [Запуск проекта](#7-запуск-проекта)
8. [Управление пользователями](#8-управление-пользователями)
9. [Роли и права доступа](#9-роли-и-права-доступа)
10. [Конфигурация](#10-конфигурация)

---

## 1. Обзор проекта

**АРМ ИБ-службы** (Автоматизированное Рабочее Место Информационной Безопасности) — это веб-приложение для управления инцидентами информационной безопасности, активами организации и ведения аудита действий пользователей.

### Основные возможности:
- Регистрация и аутентификация пользователей по ФИО
- Управление инцидентами безопасности (создание, редактирование, удаление)
- Учёт IT-активов организации (серверы, рабочие станции, сетевое оборудование)
- Формирование отчётов
- Журнал аудита всех действий в системе
- Ролевая модель доступа (Руководитель / Работник)

### Технологический стек:
- **Backend**: C++17, libpq (PostgreSQL client)
- **Frontend**: HTML5, CSS3, JavaScript (Vanilla)
- **База данных**: PostgreSQL 15
- **Контейнеризация**: Docker, Docker Compose
- **Веб-сервер**: nginx (для frontend)

---

## 2. Архитектура системы

### Структура проекта

```
pop/
├── backend/                 # Серверная часть на C++
│   ├── main.cpp            # Точка входа, маршрутизация
│   ├── http_server.h/cpp   # HTTP сервер
│   ├── handlers.h/cpp      # Обработчики API запросов
│   ├── database.h/cpp      # Работа с PostgreSQL
│   ├── auth.h/cpp          # Аутентификация
│   ├── jwt.h/cpp           # JWT токены
│   ├── json.h/cpp          # JSON парсер
│   ├── crypto.h/cpp        # Хеширование паролей
│   ├── utils.h/cpp         # Утилиты
│   ├── queries.sql         # SQL запросы
│   └── Dockerfile          # Сборка backend контейнера
│
├── frontend/               # Клиентская часть
│   ├── index.html          # Страница входа
│   ├── register.html       # Страница регистрации
│   ├── dashboard.html      # Главная панель
│   ├── incidents.html      # Управление инцидентами
│   ├── assets.html         # Управление активами
│   ├── reports.html        # Отчёты
│   ├── users.html          # Управление пользователями (только админ)
│   ├── audit.html          # Журнал аудита (только админ)
│   ├── api.js              # API клиент
│   ├── auth.js             # Модуль аутентификации
│   ├── app.js              # Общая логика приложения
│   ├── style.css           # Стили
│   ├── nginx.conf          # Конфигурация nginx
│   └── Dockerfile          # Сборка frontend контейнера
│
├── database/               # Конфигурация БД
│   ├── schema.sql          # Схема базы данных
│   ├── init.sql            # Начальные данные
│   └── Dockerfile          # Сборка БД контейнера
│
├── docker-compose.yml      # Оркестрация контейнеров
├── .env                    # Переменные окружения
└── DOCUMENTATION.md        # Эта документация
```

### Схема взаимодействия компонентов

```
┌─────────────┐     HTTP     ┌─────────────┐     TCP      ┌─────────────┐
│   Browser   │ ──────────── │   nginx     │              │             │
│  (Frontend) │    :8080     │  (Frontend) │              │  PostgreSQL │
└─────────────┘              └──────┬──────┘              │     (DB)    │
                                    │                     │    :5432    │
                              proxy │ /api/*              └──────┬──────┘
                                    │                            │
                             ┌──────▼──────┐                     │
                             │   Backend   │ ────────────────────┘
                             │   (C++)     │      libpq
                             │   :8080     │
                             └─────────────┘
```

### Docker контейнеры

| Контейнер | Образ | Порт | Назначение |
|-----------|-------|------|------------|
| pop_db_1 | postgres:15-alpine | 5432 (внутренний) | База данных PostgreSQL |
| pop_backend_1 | ubuntu:22.04 + g++ | 8080 (внутренний) | API сервер на C++ |
| pop_frontend_1 | nginx:alpine | 8080:80 | Веб-сервер для статики + прокси |

---

## 3. База данных

### Схема базы данных

База данных PostgreSQL содержит 5 основных таблиц:

#### Таблица `users` - Пользователи

```sql
CREATE TABLE users (
    id SERIAL PRIMARY KEY,
    last_name VARCHAR(100) NOT NULL,      -- Фамилия
    first_name VARCHAR(100) NOT NULL,     -- Имя
    middle_name VARCHAR(100),             -- Отчество
    password_hash VARCHAR(255) NOT NULL,  -- Хеш пароля
    salt VARCHAR(64) NOT NULL,            -- Соль для хеширования
    role VARCHAR(50) DEFAULT 'user',      -- Роль: 'admin' или 'user'
    created_at TIMESTAMP,                 -- Дата регистрации
    last_login TIMESTAMP,                 -- Последний вход
    UNIQUE(last_name, first_name, middle_name)
);
```

**Важно**: Уникальность пользователя определяется комбинацией ФИО.

#### Таблица `assets` - IT-активы

```sql
CREATE TABLE assets (
    id SERIAL PRIMARY KEY,
    name VARCHAR(255) NOT NULL,           -- Название актива
    type VARCHAR(100),                    -- Тип: server, workstation, network
    ip_address VARCHAR(45),               -- IP-адрес
    location VARCHAR(255),                -- Местоположение
    status VARCHAR(50) DEFAULT 'active',  -- Статус: active, inactive
    created_at TIMESTAMP,
    updated_at TIMESTAMP
);
```

**Типы активов**:
- `server` — Сервер
- `workstation` — Рабочая станция
- `network` — Сетевое оборудование

#### Таблица `incidents` - Инциденты безопасности

```sql
CREATE TABLE incidents (
    id SERIAL PRIMARY KEY,
    title VARCHAR(255) NOT NULL,          -- Заголовок
    description TEXT,                     -- Описание
    severity VARCHAR(20) DEFAULT 'medium', -- Критичность
    status VARCHAR(50) DEFAULT 'open',    -- Статус
    created_by INTEGER REFERENCES users(id), -- Автор
    asset_id INTEGER REFERENCES assets(id),  -- Связанный актив
    created_at TIMESTAMP,
    updated_at TIMESTAMP
);
```

**Уровни критичности** (`severity`):
- `critical` — Критический (красный)
- `high` — Высокий (оранжевый)
- `medium` — Средний (жёлтый)
- `low` — Низкий (зелёный)

**Статусы инцидентов** (`status`):
- `open` — Открыт
- `in_progress` — В работе
- `resolved` — Решён
- `closed` — Закрыт

#### Таблица `reports` - Отчёты

```sql
CREATE TABLE reports (
    id SERIAL PRIMARY KEY,
    title VARCHAR(255) NOT NULL,          -- Название
    type VARCHAR(100),                    -- Тип отчёта
    content TEXT,                         -- Содержание
    created_by INTEGER REFERENCES users(id), -- Автор
    created_at TIMESTAMP
);
```

**Типы отчётов**:
- `incidents` — По инцидентам
- `assets` — По активам
- `audit` — По аудиту
- `summary` — Сводный

#### Таблица `audit_logs` - Журнал аудита

```sql
CREATE TABLE audit_logs (
    id SERIAL PRIMARY KEY,
    user_id INTEGER REFERENCES users(id), -- Пользователь
    action VARCHAR(100) NOT NULL,         -- Действие
    details TEXT,                         -- Подробности
    created_at TIMESTAMP
);
```

**Типы действий** (`action`):
- `LOGIN` — Вход в систему
- `LOGOUT` — Выход из системы
- `CREATE_INCIDENT` — Создание инцидента
- `UPDATE_INCIDENT` — Обновление инцидента
- `DELETE_INCIDENT` — Удаление инцидента
- `CREATE_ASSET` — Создание актива
- `UPDATE_ASSET` — Обновление актива
- `DELETE_ASSET` — Удаление актива
- `CREATE_REPORT` — Создание отчёта
- `DELETE_REPORT` — Удаление отчёта
- `DELETE_USER` — Удаление пользователя

### Индексы

```sql
CREATE INDEX idx_users_fio ON users(last_name, first_name, middle_name);
CREATE INDEX idx_incidents_status ON incidents(status);
CREATE INDEX idx_incidents_severity ON incidents(severity);
CREATE INDEX idx_incidents_created_by ON incidents(created_by);
CREATE INDEX idx_incidents_asset_id ON incidents(asset_id);
CREATE INDEX idx_reports_created_by ON reports(created_by);
CREATE INDEX idx_audit_logs_user_id ON audit_logs(user_id);
CREATE INDEX idx_audit_logs_created_at ON audit_logs(created_at);
```

---

## 4. Backend API

### Базовый URL

Все API запросы отправляются на:
```
http://localhost:8080/api/
```

### Аутентификация

API использует JWT (JSON Web Token) для аутентификации. После входа клиент получает токен, который нужно передавать в заголовке:

```
Authorization: Bearer <token>
```

### Эндпоинты

#### Аутентификация

| Метод | Endpoint | Описание | Права |
|-------|----------|----------|-------|
| POST | `/api/register` | Регистрация нового пользователя | Публичный |
| POST | `/api/login` | Вход в систему | Публичный |
| GET | `/api/me` | Получить данные текущего пользователя | Авторизованный |

**POST /api/register** — Регистрация

Запрос:
```json
{
    "last_name": "Иванов",
    "first_name": "Иван",
    "middle_name": "Иванович",
    "password": "secure_password",
    "role": "user"
}
```

Ответ (201 Created):
```json
{
    "success": true,
    "message": "Пользователь зарегистрирован"
}
```

**POST /api/login** — Вход

Запрос:
```json
{
    "last_name": "Иванов",
    "first_name": "Иван",
    "middle_name": "Иванович",
    "password": "secure_password"
}
```

Ответ (200 OK):
```json
{
    "success": true,
    "token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
    "user_id": 1,
    "last_name": "Иванов",
    "first_name": "Иван",
    "middle_name": "Иванович",
    "role": "user"
}
```

**GET /api/me** — Текущий пользователь

Ответ:
```json
{
    "id": 1,
    "last_name": "Иванов",
    "first_name": "Иван",
    "middle_name": "Иванович",
    "role": "user"
}
```

#### Статистика

| Метод | Endpoint | Описание | Права |
|-------|----------|----------|-------|
| GET | `/api/stats` | Общая статистика | Авторизованный |

**GET /api/stats** — Статистика

Ответ:
```json
{
    "total_incidents": 10,
    "open_incidents": 3,
    "critical_incidents": 1,
    "in_progress_incidents": 2,
    "total_assets": 15,
    "total_users": 5,
    "activities_today": 8
}
```

#### Инциденты

| Метод | Endpoint | Описание | Права |
|-------|----------|----------|-------|
| GET | `/api/incidents` | Список всех инцидентов | Авторизованный |
| POST | `/api/incidents` | Создать инцидент | Авторизованный |
| PUT | `/api/incidents` | Обновить инцидент | Авторизованный |
| DELETE | `/api/incidents` | Удалить инцидент | Только админ |

**POST /api/incidents** — Создание инцидента

Запрос:
```json
{
    "title": "Подозрительная активность",
    "description": "Обнаружены множественные попытки входа",
    "severity": "high",
    "status": "open",
    "asset_id": 1
}
```

**PUT /api/incidents** — Обновление инцидента

Запрос:
```json
{
    "id": 1,
    "title": "Обновлённый заголовок",
    "description": "Обновлённое описание",
    "severity": "medium",
    "status": "in_progress"
}
```

**DELETE /api/incidents** — Удаление инцидента

Запрос:
```json
{
    "id": 1
}
```

#### Активы

| Метод | Endpoint | Описание | Права |
|-------|----------|----------|-------|
| GET | `/api/assets` | Список всех активов | Авторизованный |
| POST | `/api/assets` | Создать актив | Авторизованный |
| PUT | `/api/assets` | Обновить актив | Авторизованный |
| DELETE | `/api/assets` | Удалить актив | Только админ |

**POST /api/assets** — Создание актива

Запрос:
```json
{
    "name": "Новый сервер",
    "type": "server",
    "ip_address": "192.168.1.50",
    "location": "Серверная 2",
    "status": "active"
}
```

#### Отчёты

| Метод | Endpoint | Описание | Права |
|-------|----------|----------|-------|
| GET | `/api/reports` | Список всех отчётов | Авторизованный |
| POST | `/api/reports` | Создать отчёт | Авторизованный |
| DELETE | `/api/reports` | Удалить отчёт | Только админ |

**POST /api/reports** — Создание отчёта

Запрос:
```json
{
    "title": "Ежемесячный отчёт",
    "type": "summary",
    "content": "Содержание отчёта..."
}
```

#### Пользователи (только для админа)

| Метод | Endpoint | Описание | Права |
|-------|----------|----------|-------|
| GET | `/api/users` | Список всех пользователей | Только админ |
| DELETE | `/api/users` | Удалить пользователя | Только админ |

#### Аудит (только для админа)

| Метод | Endpoint | Описание | Права |
|-------|----------|----------|-------|
| GET | `/api/audit-logs` | Журнал аудита | Только админ |

### Коды ответов

| Код | Значение |
|-----|----------|
| 200 | OK — Успешный запрос |
| 201 | Created — Ресурс создан |
| 400 | Bad Request — Ошибка в данных запроса |
| 401 | Unauthorized — Требуется авторизация |
| 403 | Forbidden — Нет прав доступа |
| 404 | Not Found — Ресурс не найден |
| 500 | Internal Server Error — Ошибка сервера |

### Формат ошибок

```json
{
    "success": false,
    "error": "Описание ошибки"
}
```

---

## 5. Frontend

### Страницы приложения

| Файл | URL | Описание | Доступ |
|------|-----|----------|--------|
| index.html | / | Страница входа | Публичный |
| register.html | /register.html | Страница регистрации | Публичный |
| dashboard.html | /dashboard.html | Главная панель | Авторизованный |
| incidents.html | /incidents.html | Управление инцидентами | Авторизованный |
| assets.html | /assets.html | Управление активами | Авторизованный |
| reports.html | /reports.html | Отчёты | Авторизованный |
| users.html | /users.html | Управление пользователями | Только админ |
| audit.html | /audit.html | Журнал аудита | Только админ |

### JavaScript модули

#### api.js — HTTP клиент

```javascript
API.login(lastName, firstName, middleName, password)  // Вход
API.register(lastName, firstName, middleName, password) // Регистрация
API.getMe()              // Текущий пользователь
API.getStats()           // Статистика
API.getIncidents()       // Список инцидентов
API.createIncident(data) // Создать инцидент
API.updateIncident(data) // Обновить инцидент
API.deleteIncident(id)   // Удалить инцидент
API.getAssets()          // Список активов
API.createAsset(data)    // Создать актив
API.updateAsset(data)    // Обновить актив
API.deleteAsset(id)      // Удалить актив
API.getReports()         // Список отчётов
API.createReport(data)   // Создать отчёт
API.deleteReport(id)     // Удалить отчёт
API.getUsers()           // Список пользователей
API.deleteUser(id)       // Удалить пользователя
API.getAuditLogs()       // Журнал аудита
```

#### auth.js — Аутентификация

```javascript
Auth.login(lastName, firstName, middleName, password) // Вход
Auth.register(lastName, firstName, middleName, password) // Регистрация
Auth.logout()            // Выход
Auth.isAuthenticated()   // Проверка авторизации
Auth.getUser()           // Данные пользователя
Auth.getUserFIO()        // ФИО пользователя
Auth.getUserInitials()   // Инициалы
Auth.getToken()          // JWT токен
Auth.isAdmin()           // Проверка роли админа
Auth.requireAuth()       // Редирект если не авторизован
```

#### app.js — Общая логика

```javascript
App.init()               // Инициализация страницы
App.renderUserInfo()     // Отображение ФИО в сайдбаре
App.getRoleName(role)    // Название роли по-русски
App.formatDate(dateStr)  // Форматирование даты
App.formatShortDate(dateStr) // Короткая дата
App.escapeHtml(text)     // Экранирование HTML
App.getSeverityBadge(severity) // Бейдж критичности
App.getStatusBadge(status) // Бейдж статуса
App.getRoleBadge(role)   // Бейдж роли
App.showModal(modalId)   // Показать модальное окно
App.hideModal(modalId)   // Скрыть модальное окно
App.showLoading(containerId) // Показать спиннер
App.showEmpty(containerId, message) // Пустое состояние
```

### Хранение данных в браузере

Используется localStorage для хранения:
- `token` — JWT токен
- `user` — JSON с данными пользователя (id, lastName, firstName, middleName, role)

---

## 6. Безопасность

### Аутентификация

#### JWT (JSON Web Token)

Токены создаются при успешном входе и содержат:
- `user_id` — ID пользователя
- `role` — Роль пользователя
- `exp` — Время истечения (24 часа)

Токен подписывается секретным ключом из переменной окружения `JWT_SECRET`.

#### Хеширование паролей

Пароли хешируются с использованием SHA-256 и уникальной соли:

```
hash = SHA256(password + salt)
```

Соль генерируется случайно при регистрации (32 символа hex).

### Защита API

1. **Проверка токена** — все защищённые эндпоинты требуют валидный JWT
2. **Проверка роли** — операции удаления и админские функции доступны только для `role = 'admin'`
3. **Защита от XSS** — экранирование HTML на фронтенде
4. **CORS** — запросы только с того же origin

### Переменные безопасности (.env)

```env
DB_PASS=X9kL#mP2$vQw@nR5!bT7^cY4&dZ6*eH8
JWT_SECRET=aF3$gK7#hN9@jQ2^mS5!pV8&rX1*tZ4%wB6+cE0!yD3@fH5^kL8#nP1$qT4&vW7*zY0+bA2
```

**Важно**: В продакшене обязательно сгенерируйте свои уникальные пароли!

### Аудит

Все критические действия записываются в журнал аудита:
- Вход/выход пользователей
- Создание/изменение/удаление инцидентов
- Создание/изменение/удаление активов
- Создание/удаление отчётов
- Удаление пользователей

---

## 7. Запуск проекта

### Требования

- Docker 20.10+
- Docker Compose 1.29+
- 2 GB свободной RAM
- 1 GB свободного места на диске

### Быстрый запуск

```bash
# 1. Клонировать репозиторий (или перейти в папку проекта)
cd /path/to/pop

# 2. Запустить все контейнеры
docker-compose up --build -d

# 3. Проверить статус
docker-compose ps

# 4. Открыть в браузере
# http://localhost:8080
```

### Команды управления

```bash
# Запустить контейнеры (в фоне)
docker-compose up -d

# Пересобрать и запустить
docker-compose up --build -d

# Остановить контейнеры
docker-compose down

# Остановить и удалить данные (включая БД!)
docker-compose down -v

# Просмотр логов
docker-compose logs -f

# Логи конкретного сервиса
docker-compose logs -f backend

# Перезапустить сервис
docker-compose restart backend

# Статус контейнеров
docker-compose ps
```

### Проверка работоспособности

```bash
# Проверить, что все контейнеры запущены
docker-compose ps

# Ожидаемый вывод:
#      Name                   Command                  State                      Ports
# ---------------------------------------------------------------------------------------------
# pop_backend_1    ./server                         Up
# pop_db_1         docker-entrypoint.sh postgres    Up (healthy)   5432/tcp
# pop_frontend_1   /docker-entrypoint.sh ngin ...   Up             0.0.0.0:8080->80/tcp

# Проверить логи backend
docker-compose logs backend
# Должно быть: "Connected to database" и "Server starting on port 8080"

# Проверить API
curl http://localhost:8080/api/stats
# Должно вернуть: {"error":"Требуется авторизация"} (401)
```

### Устранение проблем

**Контейнер не запускается:**
```bash
docker-compose logs <service_name>
```

**Ошибка подключения к БД:**
```bash
# Пересоздать БД
docker-compose down -v
docker-compose up --build -d
```

**Порт 8080 занят:**
```bash
# Найти процесс
lsof -i :8080
# или изменить порт в docker-compose.yml:
# ports:
#   - "9090:80"
```

---

## 8. Управление пользователями

### Создание обычного пользователя (Работник)

1. Откройте http://localhost:8080/register.html
2. Заполните форму:
   - **Фамилия**: обязательное поле
   - **Имя**: обязательное поле
   - **Отчество**: необязательное поле
   - **Пароль**: минимум 4 символа
3. Нажмите "Зарегистрироваться"
4. После успешной регистрации вы будете перенаправлены на страницу входа

**Через API:**
```bash
curl -X POST http://localhost:8080/api/register \
  -H "Content-Type: application/json" \
  -d '{
    "last_name": "Петров",
    "first_name": "Пётр",
    "middle_name": "Петрович",
    "password": "worker123",
    "role": "user"
  }'
```

### Создание администратора (Руководитель)

**Способ 1: Через базу данных**

```bash
# Подключиться к контейнеру БД
docker exec -it pop_db_1 psql -U secuser -d security_db

# Создать администратора (замените данные на свои)
INSERT INTO users (last_name, first_name, middle_name, password_hash, salt, role) 
VALUES (
    'Директоров', 
    'Директор', 
    'Директорович', 
    'хеш_пароля', 
    'соль', 
    'admin'
);

# Выйти
\q
```

**Способ 2: Регистрация + обновление роли**

```bash
# 1. Зарегистрировать пользователя через форму или API

# 2. Подключиться к БД
docker exec -it pop_db_1 psql -U secuser -d security_db

# 3. Обновить роль
UPDATE users SET role = 'admin' 
WHERE last_name = 'Директоров' 
  AND first_name = 'Директор';

# 4. Проверить
SELECT id, last_name, first_name, role FROM users;
```

**Способ 3: Тестовый админ**

При первом запуске создаётся тестовый администратор:
- **Фамилия**: Админов
- **Имя**: Админ
- **Отчество**: Админович
- **Пароль**: admin123

**⚠️ ВАЖНО**: В продакшене обязательно удалите этого пользователя или смените пароль!

### Вход в систему

1. Откройте http://localhost:8080
2. Введите ФИО и пароль
3. Нажмите "Войти"

---

## 9. Роли и права доступа

### Роли в системе

| Роль | Название в системе | Описание |
|------|-------------------|----------|
| `admin` | Руководитель | Полный доступ ко всем функциям |
| `user` | Работник | Ограниченный доступ |

### Матрица прав доступа

| Функция | Работник (user) | Руководитель (admin) |
|---------|-----------------|----------------------|
| **Просмотр панели** | ✅ | ✅ |
| **Инциденты — просмотр** | ✅ | ✅ |
| **Инциденты — создание** | ✅ | ✅ |
| **Инциденты — редактирование** | ✅ | ✅ |
| **Инциденты — удаление** | ❌ | ✅ |
| **Активы — просмотр** | ✅ | ✅ |
| **Активы — создание** | ✅ | ✅ |
| **Активы — редактирование** | ✅ | ✅ |
| **Активы — удаление** | ❌ | ✅ |
| **Отчёты — просмотр** | ✅ | ✅ |
| **Отчёты — создание** | ✅ | ✅ |
| **Отчёты — удаление** | ❌ | ✅ |
| **Пользователи — просмотр** | ❌ | ✅ |
| **Пользователи — удаление** | ❌ | ✅ |
| **Журнал аудита** | ❌ | ✅ |

### Описание ролей

#### Работник (user)

**Назначение**: Рядовые сотрудники службы информационной безопасности.

**Возможности**:
- Просмотр статистики на главной панели
- Работа с инцидентами (создание, просмотр, редактирование)
- Работа с активами (создание, просмотр, редактирование)
- Создание и просмотр отчётов

**Ограничения**:
- Не может удалять инциденты, активы, отчёты
- Не имеет доступа к управлению пользователями
- Не имеет доступа к журналу аудита

#### Руководитель (admin)

**Назначение**: Руководитель службы информационной безопасности, старший специалист.

**Возможности**:
- Все возможности работника
- Удаление инцидентов, активов, отчётов
- Просмотр списка всех пользователей
- Удаление пользователей
- Просмотр журнала аудита

**Ответственность**:
- Контроль за работой сотрудников через журнал аудита
- Управление критическими данными (удаление)
- Управление учётными записями

---

## 10. Конфигурация

### Переменные окружения (.env)

```env
# Настройки базы данных
DB_HOST=db                    # Хост БД (имя контейнера)
DB_PORT=5432                  # Порт PostgreSQL
DB_NAME=security_db           # Имя базы данных
DB_USER=secuser               # Пользователь БД
DB_PASS=X9kL#mP2...           # Пароль БД (сгенерируйте свой!)

# Настройки JWT
JWT_SECRET=aF3$gK7#...        # Секретный ключ (минимум 64 символа!)
```

### Конфигурация nginx (frontend/nginx.conf)

```nginx
server {
    listen 80;
    server_name localhost;
    root /usr/share/nginx/html;
    index index.html;

    # Статические файлы
    location / {
        try_files $uri $uri/ =404;
    }

    # Прокси для API
    location /api/ {
        proxy_pass http://backend:8080;
        proxy_http_version 1.1;
        proxy_set_header Host $host;
        proxy_set_header X-Real-IP $remote_addr;
        proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
        proxy_set_header X-Forwarded-Proto $scheme;
    }
}
```

### Изменение порта приложения

В файле `docker-compose.yml`:
```yaml
frontend:
  ports:
    - "9090:80"  # Изменить 8080 на нужный порт
```

### Настройка для продакшена

1. **Сгенерируйте новые пароли:**
   ```bash
   # Пароль БД (32 символа)
   openssl rand -base64 24
   
   # JWT секрет (64+ символа)
   openssl rand -base64 48
   ```

2. **Обновите .env файл**

3. **Удалите тестового админа:**
   ```sql
   DELETE FROM users WHERE last_name = 'Админов';
   ```

4. **Настройте HTTPS** (используйте nginx с SSL сертификатом)

5. **Настройте бэкапы БД**

---

## Контакты и поддержка

При возникновении проблем:
1. Проверьте логи: `docker-compose logs`
2. Пересоздайте контейнеры: `docker-compose down -v && docker-compose up --build -d`
3. Убедитесь, что все порты свободны

---

*Документация актуальна на: Январь 2026*
*Версия системы: 1.0*
