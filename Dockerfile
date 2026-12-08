FROM python:3.12-slim

RUN apt-get update \
    && apt-get install -y --no-install-recommends gcc make git ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY requirements.txt .
RUN pip install --no-cache-dir -r requirements.txt

COPY . .
RUN make -C generator && scripts/get_data.sh

CMD ["python", "-m", "pytest", "-q"]
