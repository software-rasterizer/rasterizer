import json
import os.path
import re
import signal
import subprocess
from json import JSONDecodeError
from subprocess import CREATE_NEW_PROCESS_GROUP, PIPE, TimeoutExpired
from typing import Any

import colorama
from alive_progress import alive_bar
from colorama import Fore


colorama.init()


def load_config() -> dict[str, Any]:
    try:
        with open(os.path.join(os.getcwd(), "benchmarks", "config.json")) as f:
            data = json.load(f)
            print(f"{Fore.GREEN}Config loaded{Fore.RESET}")
    except JSONDecodeError:
        print(f"{Fore.RED}Invalid JSON provided in config.json{Fore.RESET}")

    return data


# start exe with command args for a model
def start_model(exeutable_path: os.PathLike | str, args: list[str]) -> None:
    proc = subprocess.Popen(
        [f"{exeutable_path}", *args],
        stdout = PIPE,
        stderr = PIPE,
        creationflags = CREATE_NEW_PROCESS_GROUP,
        text = True
    )
    out = None

    try:
        proc.communicate(timeout = 1)
    except TimeoutExpired as e:
        proc.send_signal(signal.CTRL_BREAK_EVENT)
        try:
            out, err = proc.communicate(timeout = 1)
        except TimeoutExpired:
            proc.kill()
            proc.communicate()

    if out is None:
        return

    # (\d+) first match = frames
    # frametime avg, min, max: ([\d.]+)ms \(([\d.]+) fps\)
    # triangles: ([\d.]+) \(([\d.]+) tps\)

    total_frames = re.findall(r"(\d+)", out)
    frametimes = re.findall(r"([\d.]+)ms \(([\d.]+) fps\)", out)
    triangles = re.findall(r"([\d.]+) \(([\d.]+) tps\)", out)


def get_pid() -> int:
    pass


def fetch_cpu() -> float:
    pass


def fetch_mem() -> float:
    pass


def benchmark_worker() -> None:
    pass


if __name__ == '__main__':
    try:
        try:
            config: dict[str, Any] = load_config()
            scenarios: dict[str, Any] = config["scenarios"]
            base_path: str = config["base_path"]  # base path for exes, ./exes if ran from root dir
        except KeyError:
            print(f"{Fore.RED}Misformatted JSON config, exiting{Fore.RESET}")
            exit()

        with alive_bar(len(scenarios)) as bar:
            bar.text("Loading benchmarks...")

            for scen in scenarios.values():
                bar.text(f"Benchmarking scenario {scen["name"]}...")
                start_model("./exes/base.exe", scen["command_args"])
                bar()

            bar.text("Benchmarks completed.")
            print(f"{Fore.GREEN}Benchmarks finished successfully.{Fore.RESET}")
    except KeyboardInterrupt:
        print(f"{Fore.RED}Benchmarks canceled, results have been partially saved.{Fore.RESET}")
        exit()
