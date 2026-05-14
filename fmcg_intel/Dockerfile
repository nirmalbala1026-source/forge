FROM ubuntu:22.04 AS build

ARG DEBIAN_FRONTEND=noninteractive
ARG ONNXRUNTIME_VERSION=1.17.3
ARG XGBOOST_VERSION=2.1.3

RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates \
    cmake \
    curl \
    g++ \
    git \
    make \
    pkg-config \
    unzip \
    libcurl4-openssl-dev \
    libdlib-dev \
    libeigen3-dev \
    libicu-dev \
    libnlohmann-json-dev \
    libsqlite3-dev \
    zlib1g-dev \
    && rm -rf /var/lib/apt/lists/*

RUN git clone --recursive --depth 1 --branch "v${XGBOOST_VERSION}" https://github.com/dmlc/xgboost.git /tmp/xgboost \
    && cmake -S /tmp/xgboost -B /tmp/xgboost/build \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_CXX_FLAGS="-O2 -march=x86-64" \
        -DUSE_OPENMP=ON \
        -DBUILD_WITH_CUDA=OFF \
        -DBUILD_STATIC_LIB=OFF \
        -DBUILD_TESTS=OFF \
    && cmake --build /tmp/xgboost/build --parallel \
    && cmake --install /tmp/xgboost/build --prefix /usr/local \
    && rm -rf /tmp/xgboost

RUN curl -fsSL -o /tmp/onnxruntime.tgz \
        "https://github.com/microsoft/onnxruntime/releases/download/v${ONNXRUNTIME_VERSION}/onnxruntime-linux-x64-${ONNXRUNTIME_VERSION}.tgz" \
    && mkdir -p /tmp/onnxruntime \
    && tar -xzf /tmp/onnxruntime.tgz -C /tmp/onnxruntime --strip-components=1 \
    && cp -R /tmp/onnxruntime/include/* /usr/local/include/ \
    && cp -R /tmp/onnxruntime/lib/* /usr/local/lib/ \
    && mkdir -p /usr/local/lib/cmake/onnxruntime \
    && printf '%s\n' \
        'add_library(onnxruntime SHARED IMPORTED)' \
        'set_target_properties(onnxruntime PROPERTIES' \
        '  IMPORTED_LOCATION "/usr/local/lib/libonnxruntime.so"' \
        '  INTERFACE_INCLUDE_DIRECTORIES "/usr/local/include")' \
        > /usr/local/lib/cmake/onnxruntime/onnxruntimeConfig.cmake \
    && rm -rf /tmp/onnxruntime /tmp/onnxruntime.tgz \
    && ldconfig

RUN curl -fsSL -o /usr/local/include/httplib.h \
    https://raw.githubusercontent.com/yhirose/cpp-httplib/v0.15.3/httplib.h

WORKDIR /src
COPY . .

RUN cmake -S . -B build \
        -DCMAKE_BUILD_TYPE=Release \
        -DBUILD_TESTS=OFF \
        -DCMAKE_CXX_FLAGS="-O2 -march=x86-64" \
    && cmake --build build --target fmcg_server --parallel

FROM ubuntu:22.04 AS runtime

ARG DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates \
    curl \
    libcurl4 \
    libdlib19.1 \
    libgomp1 \
    libicu70 \
    libsqlite3-0 \
    zlib1g \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /opt/fmcg

COPY --from=build /usr/local/lib/libonnxruntime.so* /usr/local/lib/
COPY --from=build /usr/local/lib/libxgboost.so* /usr/local/lib/
COPY --from=build /src/build/bin/fmcg_server ./fmcg_server
COPY --from=build /src/data /etc/fmcg
COPY --from=build /src/models /opt/fmcg/models

RUN mkdir -p /data /models \
    && sed -i 's#"data_dir": *"[^"]*"#"data_dir": "/data"#' /etc/fmcg/config.json \
    && sed -i 's#"model_dir": *"[^"]*"#"model_dir": "/models"#' /etc/fmcg/config.json \
    && sed -i 's#"db_path": *"[^"]*"#"db_path": "/data/fmcg.db"#' /etc/fmcg/config.json \
    && ldconfig

ENV LD_LIBRARY_PATH=/usr/local/lib

EXPOSE 8080

HEALTHCHECK --interval=30s --timeout=5s --start-period=20s --retries=3 \
    CMD curl -fsS http://localhost:8080/api/v1/health || exit 1

ENTRYPOINT ["./fmcg_server", "--config", "/etc/fmcg/config.json", "--mode", "server"]
