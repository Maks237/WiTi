FROM ubuntu:24.04

RUN apt-get update && \
    apt-get install -y --no-install-recommends \
        build-essential \
        openmpi-bin \
        libopenmpi-dev \
        ca-certificates && \
    rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY main.cpp Makefile run_experiment.sh ./
COPY data ./data

RUN make && chmod +x run_experiment.sh

CMD ["mpirun", "--allow-run-as-root", "--oversubscribe", "-np", "4", "./program", "data/wt40.txt", "40", "20", "5000", "data/wtopt40.txt"]
