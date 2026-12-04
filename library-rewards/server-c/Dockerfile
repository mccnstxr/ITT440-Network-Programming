FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends gcc libc6-dev libmariadb-dev \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY server.c .
RUN gcc -o server server.c -lmariadb -lpthread
CMD ["./server"]
