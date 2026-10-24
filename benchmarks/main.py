import json
import os.path
import signal
import subprocess
import time
from json import JSONDecodeError
from subprocess import PIPE, TimeoutExpired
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
        stdout=PIPE,
        stderr=PIPE
    )
    try:
        proc.communicate(timeout=1)
    except TimeoutExpired as e:
        print("out1", e.output, e.stderr)
        proc.terminate()
        try:
            out, err = proc.communicate(timeout=2)
            print("out2", out, err)
        except TimeoutExpired:
            proc.kill()
            out3, err3 = proc.communicate()
            print("out3", out3, err3)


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
                start_model("./cmake-build-debug-mingw/rasterizer.exe", scen["command_args"])
                bar()

            bar.text("Benchmarks completed.")
            print(f"{Fore.GREEN}Benchmarks finished successfully.{Fore.RESET}")
    except KeyboardInterrupt:
        print(f"{Fore.RED}Benchmarks canceled, results have been partially saved.{Fore.RESET}")
        exit()
