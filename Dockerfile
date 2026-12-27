FROM debian:bookworm-slim AS builder

RUN apt-get update \
    && apt-get install -y --no-install-recommends g++ \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /build
COPY src/ ./src/

RUN mkdir -p /app \
    && g++ -std=c++17 -pthread -O2 \
        src/http_server.cpp \
        src/auth.cpp \
        src/admin.cpp \
        src/builds.cpp \
        src/catalogue.cpp \
        src/compatibility.cpp \
        src/planner.cpp \
        src/worker.cpp \
        -o /app/PartScoutServer

FROM debian:bookworm-slim AS runtime

RUN apt-get update \
    && apt-get install -y --no-install-recommends libstdc++6 \
    && rm -rf /var/lib/apt/lists/*

ENV PORT=8080
WORKDIR /app

COPY --from=builder /app/PartScoutServer /app/PartScoutServer
COPY frontend/ /app/frontend/
COPY entrypoint.sh /app/entrypoint.sh
COPY data/config.bin data/offers.bin data/prices.bin data/products.bin /app/seed_data/
COPY data/users.bin /app/seed_data/users.bin
COPY data/leaked_passwords.txt /app/seed_data/leaked_passwords.txt

RUN chmod 755 /app/entrypoint.sh

EXPOSE 8080
ENTRYPOINT ["/app/entrypoint.sh"]
