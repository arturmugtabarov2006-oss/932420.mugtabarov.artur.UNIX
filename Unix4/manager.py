from flask import Flask, request
import redis

app = Flask(__name__)
r = redis.Redis(host='redis', port=6379)

@app.route('/task', methods=['POST'])
def add_task():
    task = request.data.decode('utf-8')
    r.rpush('task_queue', task)
    return "Task added\n", 200

if __name__ == '__main__':
    app.run(host='0.0.0.0', port=5000)