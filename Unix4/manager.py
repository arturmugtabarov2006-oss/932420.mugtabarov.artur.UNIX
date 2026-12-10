import pika, os
from flask import Flask, request

app = Flask(__name__)
host = os.getenv('BROKER_HOST', 'localhost')
connection = pika.BlockingConnection(pika.ConnectionParameters(host=host))
channel = connection.channel()
channel.queue_declare(queue='task_queue', durable=True)

@app.route('/task', methods=['POST'])
def add_task():
    task = request.data.decode('utf-8')
    channel.basic_publish(
        exchange='',
        routing_key='task_queue',
        body=task,
        properties=pika.BasicProperties(delivery_mode=2)
    )
    return "Task added\n", 200

if __name__ == '__main__':
    app.run(host='0.0.0.0', port=5000)