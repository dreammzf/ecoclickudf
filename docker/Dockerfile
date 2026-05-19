FROM ubuntu:22.04 AS builder

RUN apt-get update \
    && apt-get install -y --no-install-recommends ca-certificates cmake g++ make \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /build
COPY CMakeLists.txt ./
COPY src ./src
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build --parallel

FROM clickhouse/clickhouse-server:25.8

COPY --from=builder /build/build/econ_udf /var/lib/clickhouse/user_scripts/econ_udf
COPY docker/clickhouse/user_scripts/*.sh /var/lib/clickhouse/user_scripts/
COPY docker/clickhouse/config.d/*.xml /etc/clickhouse-server/config.d/
COPY docker/clickhouse/functions/*.xml /etc/clickhouse-server/functions/

RUN chmod +x /var/lib/clickhouse/user_scripts/econ_udf /var/lib/clickhouse/user_scripts/*.sh \
    && chown -R clickhouse:clickhouse /var/lib/clickhouse/user_scripts /etc/clickhouse-server/functions
