FROM python:3.9-alpine
WORKDIR /app
RUN pip install flask pika
COPY manager.py worker.py ./