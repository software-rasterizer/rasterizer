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


# start exe with command args for a model
def start_model(exeutable_path: os.PathLike | str, args: list[str]) -> str | None:
    proc = subprocess.Popen(
        [f"{exeutable_path}", *args],
        stdout = PIPE,
        stderr = PIPE,
        creationflags = CREATE_NEW_PROCESS_GROUP,
        text = True
    )
    out = None

    pid = proc.pid
    # TODO: start cpu and memory stats here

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
        return None

    return out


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
                output = start_model("./exes/base.exe", scen["command_args"])

                if not output:
                    bar.text(f"Error benchmarking {scen["name"]}")
                    raise Exception(f"Error benchmarking {scen["name"]}")

                stats = parse_output(output)
                bar()

            bar.text("Benchmarks completed.")
            print(f"{Fore.GREEN}Benchmarks finished successfully.{Fore.RESET}")
    except KeyboardInterrupt:
        print(f"{Fore.RED}Benchmarks canceled, results have been partially saved.{Fore.RESET}")
        exit()
