FROM ubuntu:22.04

RUN apt-get update && apt-get install -y \
    g++ \
    libpq-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY . .

RUN g++ -std=c++17 -O2 -o server \
    main.cpp \
    utils.cpp \
    crypto.cpp \
    json.cpp \
    jwt.cpp \
    http_server.cpp \
    database.cpp \
    auth.cpp \
    handlers.cpp \
    -I/usr/include/postgresql -lpq -lpthread


CMD ["./server"]
