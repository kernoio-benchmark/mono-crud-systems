FROM gcc:13 AS builder
RUN apt-get update && apt-get install -y \
    cmake \
    libboost-system-dev \
    libssl-dev \
    zlib1g-dev \
    libpqxx-dev \
    libasio-dev \
    curl \
    && rm -rf /var/lib/apt/lists/*

# Download Crow single-header (works on all architectures)
RUN curl -L https://github.com/CrowCpp/Crow/releases/download/v1.2.0/crow_all.h \
    -o /usr/local/include/crow.h

WORKDIR /app
COPY CMakeLists.txt .
COPY src/ ./src/
RUN cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build

FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y \
    libpq5 libpqxx-dev libboost-system-dev libssl3 curl \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY --from=builder /app/build/crud_app ./crud_app
EXPOSE 8080
CMD ["./crud_app"]
