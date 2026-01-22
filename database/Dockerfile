FROM postgres:15-alpine

COPY schema.sql /docker-entrypoint-initdb.d/01-schema.sql
COPY init.sql /docker-entrypoint-initdb.d/02-init.sql

