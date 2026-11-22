import asyncio
import csv
import json
import os.path
import re
import signal
import statistics
import subprocess
import threading
import time
from json import JSONDecodeError
from subprocess import CREATE_NEW_PROCESS_GROUP, PIPE, TimeoutExpired
from typing import Any

import psutil
from colorama import Fore

from constants import get_constants


constants = get_constants()


def load_config() -> dict[str, Any]:
    try:
        with open(os.path.join(os.getcwd(), "benchmarks", "config.json")) as f:
            data = json.load(f)
            print(f"{Fore.GREEN}Config loaded{Fore.RESET}")
    except JSONDecodeError:
        print(f"{Fore.RED}Invalid JSON provided in config.json{Fore.RESET}")

    return data


def parse_output(output: str):
    total_frames = re.findall(r"(\d+)", output)
    frametimes = re.findall(r"([\d.]+)ms \(([\d.]+) fps\)", output)
    triangles = re.findall(r"([\d.]+) \(([\d.]+) tps\)", output)

    return {
        "total_frames": total_frames[0],
        "frame_time": {
            "avg": frametimes[0][0],
            "min": frametimes[1][0],
            "max": frametimes[2][0]
        },
        "fps": {
            "avg": frametimes[0][1],
            "min": frametimes[2][1],
            "max": frametimes[1][1]
        },
        "triangles": {
            "count": triangles[0][0],
            "tps": triangles[0][1]
        }
    }


def load_stats_csv():
    """

    :return:
    """
    with open(os.path.join(os.getcwd(), "samples", "frames.csv"), "r") as f:
        frames = csv.reader(f)

        parsed_frames = []
        for frame in frames:
            parsed_frames.append(float(frame[1]))

    return parsed_frames

def benchmark_worker(pid: int, name: str, spinup: float) -> None:
    cpu_samples = []
    mem_samples = []

    asyncio.run(asyncio.sleep(spinup))

    try:
        process = psutil.Process(pid)
        process.cpu_percent()  # first call returns 0.0, rest will be correct

        while process.is_running():
            asyncio.run(asyncio.sleep(0.05))
            # sample rate of 20hz
            cpu = process.cpu_percent()
            mem = process.memory_info().rss / 1024 ** 2
            cpu_samples.append(cpu / float(constants.CORE_COUNT))
            mem_samples.append(mem)  # append in MB
    except psutil.NoSuchProcess:
        pass
    finally:
        cpu_mem_stats = {
            "cpu": {
                "avg": statistics.fmean(cpu_samples),
                "samples": cpu_samples
            },
            "mem": {
                "avg": statistics.fmean(mem_samples),
                "samples": mem_samples
            }
        }

        with open(os.path.join(os.getcwd(), f"samples/{time.strftime("%Y%m%d-%H%M")}-{name}.json"), "w") as f:
            json.dump(cpu_mem_stats, f)


# start exe with command args for a model
def start_model(exeutable_path: os.PathLike | str, args: list[str], name: str, spinup: float) -> str | None:
    proc = subprocess.Popen(
        [f"{exeutable_path}", *args],
        stdout = PIPE,
        stderr = PIPE,
        creationflags = CREATE_NEW_PROCESS_GROUP,
        text = True
    )
    out = None

    pid = proc.pid
    thread = threading.Thread(target = benchmark_worker, args = (pid, name, spinup,))
    thread.start()

    try:
        proc.communicate(timeout = constants.PROCESS_TIMEOUT)
    except (TimeoutExpired, KeyboardInterrupt) as e:
        proc.send_signal(signal.CTRL_BREAK_EVENT)
        try:
            out, err = proc.communicate(timeout = 2)
        except TimeoutExpired:
            proc.kill()
            proc.communicate()
        # pass up
        if isinstance(e, KeyboardInterrupt):
            raise KeyboardInterrupt

    if out is None:
        return None

    return out
