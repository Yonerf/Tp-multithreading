import numpy as np

from queue_client import QueueClient
from task import Task

NB_TASKS = 10


class Boss(QueueClient):
    def run(self):
        for i in range(NB_TASKS):
            self.task_queue.put(Task(i))
            print(f"Tâche {i} envoyée", flush=True)

        for _ in range(NB_TASKS):
            task = self.result_queue.get()
            correct = np.allclose(task.a @ task.x, task.b)
            status = "OK" if correct else "ERREUR"
            print(
                f"Tâche {task.identifiant} : taille={task.size}, "
                f"temps={task.time:.3f}s, {status}",
                flush=True,
            )


if __name__ == "__main__":
    boss = Boss()
    boss.run()
