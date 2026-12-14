FROM ubuntu:24.04 AS build

RUN apt-get update \
    && apt-get install -y --no-install-recommends build-essential cmake libpq-dev libssl-dev qt6-base-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY CMakeLists.txt ./
COPY src/ src/
COPY db/queries/ db/queries/
RUN cmake -S . -B /build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build /build --parallel 2

FROM ubuntu:24.04

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        fonts-dejavu-core libpq5 libqt6widgets6 libssl3t64 libxcb-cursor0 qt6-qpa-plugins qt6-translations-l10n \
    && rm -rf /var/lib/apt/lists/*

COPY --from=build /build/MediaAccess /usr/local/bin/MediaAccess
USER 1000:1000
ENTRYPOINT ["/usr/local/bin/MediaAccess"]
