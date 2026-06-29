# Build stage
FROM node:20-alpine AS builder

WORKDIR /app

# Copy package files
COPY package*.json ./

# Install all dependencies (including dev)
RUN npm ci

# Copy source code
COPY tsconfig.json ./
COPY src ./src

# Build the application
RUN npm run build

# Production stage
FROM node:20-alpine AS production

WORKDIR /app

# Create non-root user
RUN addgroup -g 1001 -S wordlegame && \
    adduser -S wordlegame -u 1001 -G wordlegame

# Copy package files
COPY package*.json ./

# Install production dependencies only
RUN npm ci --only=production && \
    npm cache clean --force

# Copy built application from builder stage
COPY --from=builder /app/dist ./dist

# Bake in the build-time config artifact. `.env` is REQUIRED — this COPY (and
# therefore the build) fails if it is missing. Create it first with
# `cp .env.example .env`. The entrypoint exports it at startup.
COPY .env ./
COPY docker-entrypoint.sh ./

# Secret file served at /hidd3n_<token>.txt — carries the meta-track flag.
COPY message.txt ./

# Set ownership (and make the entrypoint executable)
RUN chmod +x docker-entrypoint.sh && chown -R wordlegame:wordlegame /app

# Switch to non-root user
USER wordlegame

# Expose the application port
EXPOSE 19931

# Set environment variables (values loaded from .env at startup take precedence)
ENV NODE_ENV=production
ENV PORT=19931

# Health check
HEALTHCHECK --interval=30s --timeout=3s --start-period=5s --retries=3 \
    CMD wget --no-verbose --tries=1 --spider http://localhost:19931/api/health || exit 1

# Load the baked .env, then start the application
ENTRYPOINT ["/app/docker-entrypoint.sh"]
CMD ["node", "dist/index.js"]
