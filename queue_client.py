from manager import AUTHKEY, HOST, PORT, QueueManager


class QueueClient:
    def __init__(self):
        manager = QueueManager(address=(HOST, PORT), authkey=AUTHKEY)
        manager.connect()
        self.task_queue = manager.get_task_queue()
        self.result_queue = manager.get_result_queue()


if __name__ == "__main__":
    client = QueueClient()
    print("Connexion réussie")
