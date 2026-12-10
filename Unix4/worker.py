import pika, os, time

host = os.getenv('BROKER_HOST', 'localhost')
connection = pika.BlockingConnection(pika.ConnectionParameters(host=host))
channel = connection.channel()
channel.queue_declare(queue='task_queue', durable=True)
channel.basic_qos(prefetch_count=1)

def callback(ch, method, properties, body):
    task = body.decode('utf-8')
    print(f"[{os.environ.get('HOSTNAME')}] Processing: {task}", flush=True)
    time.sleep(1)
    result = task[::-1]
    print(f"[{os.environ.get('HOSTNAME')}] Done: {task} -> {result}", flush=True)
    ch.basic_ack(delivery_tag=method.delivery_tag)

channel.basic_consume(queue='task_queue', on_message_callback=callback, auto_ack=False)
print('Waiting for messages...', flush=True)
channel.start_consuming()