import json
import time

import numpy as np


class Task:
    def __init__(self, identifiant=0, size=None):
        self.identifiant = identifiant
        # choosee the size of the problem
        self.size = size or np.random.randint(300, 3_000)
        # Generate the input of the problem
        self.a = np.random.rand(self.size, self.size)
        self.b = np.random.rand(self.size)
        # prepare room for the results
        self.x = np.zeros(self.size)
        self.time = 0

    def to_json(self) -> str:
        task_data = {
            "identifiant": self.identifiant,
            "size": self.size,
            "a": self.a.tolist(),
            "b": self.b.tolist(),
            "x": self.x.tolist(),
            "time": self.time,
        }
        return json.dumps(task_data)

    @staticmethod
    def from_json(text: str) -> "Task":
        task_data = json.loads(text)
        task = Task(task_data["identifiant"], task_data["size"])
        task.a = np.array(task_data["a"])
        task.b = np.array(task_data["b"])
        task.x = np.array(task_data["x"])
        task.time = task_data["time"]
        return task

    def __eq__(self, other: "Task") -> bool:
        return (
            self.identifiant == other.identifiant
            and self.size == other.size
            and np.array_equal(self.a, other.a)
            and np.array_equal(self.b, other.b)
            and np.array_equal(self.x, other.x)
            and self.time == other.time
        )

    def work(self):
        start = time.perf_counter()
        self.x = np.linalg.solve(self.a, self.b)
        self.time = time.perf_counter() - start
