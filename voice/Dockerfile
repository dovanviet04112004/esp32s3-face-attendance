# The kiosk's voice on a GPU (KEHOACH 7.8): gen_voice.py speaks the prompts, name_worker.py the names.
# docker-compose.yml names the command, the GPU and the caches; uv.lock pins every package.
FROM python:3.12-slim-bookworm

ENV PYTHONUNBUFFERED=1 \
    PYTHONDONTWRITEBYTECODE=1 \
    UV_LINK_MODE=copy \
    UV_COMPILE_BYTECODE=1 \
    UV_PYTHON_DOWNLOADS=never \
    UV_PROJECT_ENVIRONMENT=/opt/venv \
    PATH=/opt/venv/bin:$PATH

COPY --from=ghcr.io/astral-sh/uv:0.12 /uv /uvx /usr/local/bin/

WORKDIR /app

# torch and its CUDA wheels take this layer; a script edit leaves it cached.
COPY pyproject.toml uv.lock ./
RUN --mount=type=cache,target=/root/.cache/uv \
    uv sync --frozen --no-install-project

# Triton builds its kernel launcher with the C compiler the first time OmniVoice's Qwen3 runs.
RUN apt-get update && apt-get install -y --no-install-recommends gcc libc6-dev \
    && rm -rf /var/lib/apt/lists/*

COPY gen_voice.py name_worker.py ./
