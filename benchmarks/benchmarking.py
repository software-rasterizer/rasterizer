import asyncio
import csv
import multiprocessing
import os.path
import signal
import subprocess
import time
from subprocess import CREATE_NEW_PROCESS_GROUP, PIPE, TimeoutExpired
from typing import Any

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
        self.results = {}

    @staticmethod
    def _load_stats_csv():
        """
        load stats csv recorded by rasterizer

        :return:
        """

        frame_hash: str = ""

        with open(os.path.join(os.getcwd(), "samples", "frames.csv"), "r") as f:
            frames = csv.reader(f)

            parsed_frames = []
            for frame in frames:
                if not frame[1].isalpha():
                    if not frame_hash:
                        frame_hash = frame[2]
                    parsed_frames.append(float(frame[1]))

        return parsed_frames, frame_hash

    @staticmethod
    def _benchmark_worker(spinup: float, pid: int, conn) -> None:
        """
        record cpu and memory stats for benchmarking process

        :param spinup: spinup time, wait x amount before recording
        :param conn: multiprocessing pipe conn to parent process
        :return:
        """

        cpu_samples = []
        mem_samples = []

        asyncio.run(asyncio.sleep(spinup))

        try:
            process = psutil.Process(pid)
            process.cpu_percent()  # first call returns 0.0, rest will be correct

            while process.is_running():
                time.sleep(0.05)
                # sampling rate of 20hz
                cpu = process.cpu_percent()
                mem = process.memory_info().rss / 1024 ** 2

                # skip non-faulty readings
                if cpu > 0.01:
                    cpu_samples.append(cpu / float(constants.CORE_COUNT))
                if mem > 0.01:
                    mem_samples.append(mem)  # append in MB
        except psutil.NoSuchProcess:
            pass
        finally:
            conn.send(
                {
                    "cpu": cpu_samples,
                    "mem": mem_samples
                }
            )
            conn.close()

    def _handle_results(self) -> dict[str, Any]:
        frames, frame_hash = self._load_stats_csv()
        cpu_samples, mem_samples = self.proc_samples.values()

        ft_stats = {
            "avg": np.average(frames),
            "min": np.min(frames),
            "max": np.max(frames),
            "p50": np.percentile(frames, 50),
            "p95": np.percentile(frames, 95),
            "p99": np.percentile(frames, 99),
        }
        cpu_stats = {
            "avg": np.average(cpu_samples),
            "min": np.min(cpu_samples),
            "max": np.max(cpu_samples),
            "p50": np.percentile(cpu_samples, 50),
            "p95": np.percentile(cpu_samples, 95),
            "p99": np.percentile(cpu_samples, 99),
        }
        mem_stats = {
            "avg": np.average(mem_samples),
            "min": np.min(mem_samples),
            "max": np.max(mem_samples),
            "p50": np.percentile(mem_samples, 50),
            "p95": np.percentile(mem_samples, 95),
            "p99": np.percentile(mem_samples, 99),
        }

        return {
            "frame_hash": frame_hash,
            "ft": ft_stats,
            "cpu": cpu_stats,
            "mem": mem_stats
        }

    def start(self, executable_path: os.PathLike | str, args: list[str], spinup: float) -> dict[str, Any] | None:
        """
        entry method for this class, start benchmarking a process and save results

        :param executable_path:
        :param args:
        :param spinup:
        :return:
        """

        proc = subprocess.Popen(
            [f"{executable_path}", "-b", *args],
            stdout = PIPE,
            stderr = PIPE,
            creationflags = CREATE_NEW_PROCESS_GROUP,
            text = True
        )

        parent_conn, child_conn = multiprocessing.Pipe(duplex = False)
        bench_proc = multiprocessing.Process(
            target = Benchmarker._benchmark_worker, args = (spinup, proc.pid, child_conn,), name = "Benchmarker"
        )
        bench_proc.start()

        try:
            proc.communicate(timeout = constants.PROCESS_TIMEOUT)
        except (TimeoutExpired, KeyboardInterrupt) as e:
            proc.send_signal(signal.CTRL_BREAK_EVENT)
            try:
                proc.communicate(timeout = 2)
            except TimeoutExpired:
                proc.kill()
                proc.communicate()

            # pass up
            if isinstance(e, KeyboardInterrupt):
                raise KeyboardInterrupt
        finally:
            # wait for process to finish up
            bench_proc.join(timeout = 2)

            if bench_proc.is_alive():
                bench_proc.kill()
                bench_proc.join()

            if parent_conn.poll(1):
                self.proc_samples = parent_conn.recv()

            parent_conn.close()

        if proc.returncode == 0:
            try:
                results = self._handle_results()
                return results
            except ValueError:
                print("Error collecting results.")

        return None