import asyncio
import csv
import json
import os.path
import signal
import subprocess
import threading
import time
from subprocess import CREATE_NEW_PROCESS_GROUP, PIPE, TimeoutExpired

import numpy as np
import psutil

from constants import get_constants


constants = get_constants()


class Benchmarker:
    def __init__(self):
        self.proc_samples = {
            "cpu": [],
            "ram": []
        }
        self.proc = None
        self.results = {}

    @staticmethod
    def _load_stats_csv():
        """
        load stats csv recorded by rasterizer

        :return:
        """

        with open(os.path.join(os.getcwd(), "samples", "frames.csv"), "r") as f:
            frames = csv.reader(f)

            parsed_frames = []
            for frame in frames:
                parsed_frames.append(float(frame[1]))

        return parsed_frames

    def _benchmark_worker(self, name: str, spinup: float) -> None:
        """
        record cpu and memory stats for benchmarking process

        :param name: name of the benchmark
        :param spinup: spinup time, wait x amount before recording
        :return:
        """

        cpu_samples = []
        mem_samples = []

        asyncio.run(asyncio.sleep(spinup))

        try:
            process = psutil.Process(self.proc.pid)
            process.cpu_percent()  # first call returns 0.0, rest will be correct

            while process.is_running():
                asyncio.run(asyncio.sleep(0.05))
                # sample rate of 20hz
                cpu = process.cpu_percent()
                mem = process.memory_info().rss / 1024 ** 2

                # record non-faulty readings
                if cpu > 0.01: cpu_samples.append(cpu / float(constants.CORE_COUNT))
                if mem > 0.01: mem_samples.append(mem)  # append in MB
        except psutil.NoSuchProcess:
            pass
        finally:
            self.proc_samples["cpu"] = cpu_samples
            self.proc_samples["mem"] = mem_samples

    def _handle_results(self) -> None:
        frames = self._load_stats_csv()
        cpu_samples, mem_samples = self.proc_samples.values()

        ft_stats = {
            "avg": np.average(frames),
            "min": np.min(frames),
            "max": np.max(frames),
            "p95": np.percentile(frames, 95),
            "p99": np.percentile(frames, 99),
        }
        cpu_stats = {
            "avg": np.average(cpu_samples),
            "min": np.min(cpu_samples),
            "max": np.max(cpu_samples),
            "p95": np.percentile(cpu_samples, 95),
            "p99": np.percentile(cpu_samples, 99),
        }
        mem_stats = {
            "avg": np.average(mem_samples),
            "min": np.min(mem_samples),
            "max": np.max(mem_samples),
            "p95": np.percentile(mem_samples, 95),
            "p99": np.percentile(mem_samples, 99),
        }

        with open(f"samples/{time.strftime("%Y%m%d-%H%M")}-results.json", "w") as f:
            json.dump(
                {
                    "ft": ft_stats,
                    "cpu": cpu_stats,
                    "mem": mem_stats
                }, f
            )

        return None

    def start(self, executable_path: os.PathLike | str, args: list[str], name: str, spinup: float) -> None:
        """
        entry method for this class, start benchmarking a process and save results

        :param executable_path:
        :param args:
        :param name:
        :param spinup:
        :return:
        """

        self.proc = subprocess.Popen(
            [f"{executable_path}", *args],
            stdout = PIPE,
            stderr = PIPE,
            creationflags = CREATE_NEW_PROCESS_GROUP,
            text = True
        )

        thread = threading.Thread(target = self._benchmark_worker, args = (name, spinup,))
        thread.start()

        try:
            self.proc.communicate(timeout = constants.PROCESS_TIMEOUT)
        except (TimeoutExpired, KeyboardInterrupt) as e:
            self.proc.send_signal(signal.CTRL_BREAK_EVENT)
            try:
                self.proc.communicate(timeout = 2)
            except TimeoutExpired:
                self.proc.kill()
                self.proc.communicate()
            # pass up
            if isinstance(e, KeyboardInterrupt):
                raise KeyboardInterrupt

        self._handle_results()

        return None
