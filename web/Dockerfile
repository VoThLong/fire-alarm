FROM node:24-slim
# Node 24 LTS — better-sqlite3 ^12 không phát hành prebuilt binary cho Node 20 (EOL 4/2026),
# mà image slim không có python/make/g++ để compile từ nguồn.
WORKDIR /app
ENV NODE_ENV=production

COPY package.json package-lock.json ./
RUN npm ci --omit=dev

COPY src ./src
COPY public ./public

EXPOSE 3000
CMD ["node", "src/server.js"]
