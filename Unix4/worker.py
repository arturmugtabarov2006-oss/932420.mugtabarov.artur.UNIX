import redis
import time
import os

r = redis.Redis(host='redis', port=6379)
worker_id = os.environ.get('HOSTNAME', 'unknown')

while True:
    task = r.blpop('task_queue', timeout=0)[1].decode('utf-8')
    result = task[::-1]
    print(f"[{worker_id}] Processed: {task} -> {result}")
    time.sleep(1)