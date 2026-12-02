FROM debian:bookworm-slim

RUN apt-get update \
    && apt-get install -y --no-install-recommends g++ curl ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY cpp_web_server.cpp ./
COPY index.html script.js styles.css ./
COPY Docs ./Docs
COPY uploads ./uploads
RUN mkdir -p data \
    && g++ -std=c++17 -O2 cpp_web_server.cpp -o cpp_web_server

ENV PORT=8124
EXPOSE 8124
CMD ["./cpp_web_server"]
