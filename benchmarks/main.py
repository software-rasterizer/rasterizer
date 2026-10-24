import json
import os.path
import time
from json import JSONDecodeError
from typing import Any

import colorama
from alive_progress import alive_bar
from colorama import Fore


colorama.init()


def load_config() -> dict[str, Any]:
    try:
        with open(os.path.join(os.getcwd(), "config.json")) as f:
            data = json.load(f)
            print(f"{Fore.GREEN}Config loaded{Fore.RESET}")
    except JSONDecodeError:
        print(f"{Fore.RED}Invalid JSON provided in config.json{Fore.RESET}")

    return data


# start exe with command args for a model
def start_model(name: str, args: list[str]) -> None:
    pass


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
        with alive_bar(100) as bar:
            bar.text("Loading benchmarks...")
            config = load_config()
            bar.text("Loaded...")

            try:
                scenarios = config["scenarios"]
                base_path = config["base_path"]  # base path for exes, ./exes if ran from root dir
            except KeyError as e:
                print(f"{Fore.RED}Misformatted JSON config, exiting{Fore.RESET}")

            for i in range(100):
                bar.text(f"Benchmarking model {i}...")
                time.sleep(0.1)
                bar()

            bar.text("Benchmarks completed.")
            print(f"{Fore.GREEN}Benchmarks finished successfully.{Fore.RESET}")
    except KeyboardInterrupt:
        print(f"{Fore.RED}Benchmarks canceled, results have been partially saved.{Fore.RESET}")
