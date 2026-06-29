FROM python:3.11
WORKDIR /app
COPY requirements.txt .
RUN pip install --no-cache-dir -r requirements.txt
COPY . .

ENV CRYPTO_SERVER_URL="http://localhost:8000"
ENV HOST="0.0.0.0"
ENV PORT="8080"
EXPOSE 8080
CMD ["python", "server.py"]
