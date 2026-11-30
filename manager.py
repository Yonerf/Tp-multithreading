from multiprocessing import Queue
from multiprocessing.managers import BaseManager


HOST = "127.0.0.1"
PORT = 50000
AUTHKEY = b"tp-multithreading"


class QueueManager(BaseManager) :
    task_queue = Queue()
    result_queue = Queue()

def get_task_queue() :
    return QueueManager.task_queue

def get_result_queue() :
    return QueueManager.result_queue

QueueManager.register("get_task_queue", callable=get_task_queue)
QueueManager.register("get_result_queue", callable=get_result_queue)

def main() : 
    manager = QueueManager(address=(HOST, PORT), authkey=AUTHKEY)
    server = manager.get_server()
    print(f"Serveur démarré sur {HOST}:{PORT}")
    server.serve_forever()

    
if __name__ == "__main__" :
    main()