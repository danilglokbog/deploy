-- create_user
INSERT INTO users (last_name, first_name, middle_name, password_hash, salt, role) 
VALUES ($1, $2, $3, $4, $5, $6) RETURNING id, last_name, first_name, middle_name, role;

-- get_user_by_fio
SELECT id, last_name, first_name, middle_name, password_hash, salt, role, created_at, last_login 
FROM users WHERE last_name = $1 AND first_name = $2 AND (middle_name = $3 OR (middle_name IS NULL AND $3 = ''));

-- get_user_by_id
SELECT id, last_name, first_name, middle_name, password_hash, salt, role, created_at, last_login 
FROM users WHERE id = $1;

-- get_all_users
SELECT id, last_name, first_name, middle_name, role, created_at, last_login 
FROM users ORDER BY last_name, first_name;

-- delete_user
DELETE FROM users WHERE id = $1;

-- count_users
SELECT COUNT(*) as count FROM users;

-- create_incident
INSERT INTO incidents (title, description, severity, status, created_by, asset_id) 
VALUES ($1, $2, $3, $4, $5, NULLIF($6, '')::INTEGER) RETURNING id;

-- get_all_incidents
SELECT i.id, i.title, i.description, i.severity, i.status, i.created_at, i.updated_at,
       i.created_by, u.last_name || ' ' || u.first_name || COALESCE(' ' || u.middle_name, '') as creator_fio,
       i.asset_id, a.name as asset_name
FROM incidents i 
LEFT JOIN users u ON i.created_by = u.id 
LEFT JOIN assets a ON i.asset_id = a.id
ORDER BY i.created_at DESC;

-- get_incident_by_id
SELECT i.id, i.title, i.description, i.severity, i.status, i.created_at, i.updated_at,
       i.created_by, u.last_name || ' ' || u.first_name || COALESCE(' ' || u.middle_name, '') as creator_fio,
       i.asset_id, a.name as asset_name
FROM incidents i 
LEFT JOIN users u ON i.created_by = u.id 
LEFT JOIN assets a ON i.asset_id = a.id
WHERE i.id = $1;

-- update_incident
UPDATE incidents SET title = $1, description = $2, severity = $3, status = $4, updated_at = CURRENT_TIMESTAMP 
WHERE id = $5 RETURNING id;

-- delete_incident
DELETE FROM incidents WHERE id = $1;

-- count_incidents
SELECT COUNT(*) as count FROM incidents;

-- count_open_incidents
SELECT COUNT(*) as count FROM incidents WHERE status = 'open';

-- count_critical_incidents
SELECT COUNT(*) as count FROM incidents WHERE severity = 'critical';

-- count_in_progress_incidents
SELECT COUNT(*) as count FROM incidents WHERE status = 'in_progress';

-- count_activities_today
SELECT COUNT(*) as count FROM audit_logs WHERE DATE(created_at) = CURRENT_DATE;

-- create_asset
INSERT INTO assets (name, type, ip_address, location, status) 
VALUES ($1, $2, $3, $4, $5) RETURNING id;

-- get_all_assets
SELECT id, name, type, ip_address, location, status, created_at, updated_at 
FROM assets ORDER BY created_at DESC;

-- get_asset_by_id
SELECT id, name, type, ip_address, location, status, created_at, updated_at 
FROM assets WHERE id = $1;

-- update_asset
UPDATE assets SET name = $1, type = $2, ip_address = $3, location = $4, status = $5, updated_at = CURRENT_TIMESTAMP 
WHERE id = $6 RETURNING id;

-- delete_asset
DELETE FROM assets WHERE id = $1;

-- count_assets
SELECT COUNT(*) as count FROM assets;

-- create_report
INSERT INTO reports (title, type, content, created_by) 
VALUES ($1, $2, $3, $4) RETURNING id;

-- get_all_reports
SELECT r.id, r.title, r.type, r.content, r.created_at,
       r.created_by, u.last_name || ' ' || u.first_name || COALESCE(' ' || u.middle_name, '') as creator_fio
FROM reports r 
LEFT JOIN users u ON r.created_by = u.id
ORDER BY r.created_at DESC;

-- get_report_by_id
SELECT r.id, r.title, r.type, r.content, r.created_at,
       r.created_by, u.last_name || ' ' || u.first_name || COALESCE(' ' || u.middle_name, '') as creator_fio
FROM reports r 
LEFT JOIN users u ON r.created_by = u.id
WHERE r.id = $1;

-- delete_report
DELETE FROM reports WHERE id = $1;

-- create_audit_log
INSERT INTO audit_logs (user_id, action, details) VALUES ($1, $2, $3) RETURNING id;

-- get_audit_logs
SELECT a.id, a.user_id, a.action, a.details, a.created_at,
       u.last_name || ' ' || u.first_name || COALESCE(' ' || u.middle_name, '') as user_fio
FROM audit_logs a 
LEFT JOIN users u ON a.user_id = u.id
ORDER BY a.created_at DESC
LIMIT 100;
