import os.path
from typing import Any

import colorama
from alive_progress import alive_bar
from colorama import Fore

from benchmarking import load_stats_csv, start_model
from config import load_config
from constants import get_constants


colorama.init()
constants = get_constants()

if __name__ == '__main__':
    try:
        try:
            config: dict[str, Any] = load_config()
            scenarios: dict[str, Any] = config["scenarios"]
            runs_per_scenario: int = config["runs_per_scenario"]
            run_time: int = config["run_time"]
            spinup_time: int = config["spinup_time"]

        except KeyError:
            print(f"{Fore.RED}Misformatted JSON config, exiting{Fore.RESET}")
            exit()

        constants.PROCESS_TIMEOUT = run_time

        # create samples dir
        if not os.path.exists(os.path.join(os.getcwd(), "samples")):
            os.mkdir(os.path.join(os.getcwd(), "samples"))

        # benchmark
        with alive_bar(len(scenarios) * runs_per_scenario) as bar:
            bar.text("Loading benchmarks...")

            for i in range(runs_per_scenario):
                for scen in scenarios.values():
                    bar.text(f"Benchmarking scenario {scen["name"]} (Run: {i + 1})...")
                    output = start_model("./exes/base.exe", scen["command_args"], scen["name"], spinup_time)

                    if not output:
                        bar.text(f"Error benchmarking {scen["name"]}")
                        raise Exception(f"Error benchmarking {scen["name"]}")

                    stats = load_stats_csv()
                    print(stats)
                    bar()

            bar.text("Benchmarks completed.")
            print(f"{Fore.GREEN}Benchmarks finished successfully.{Fore.RESET}")
    except KeyboardInterrupt:
        print(f"{Fore.RED}Benchmarks canceled, results have been partially saved.{Fore.RESET}")
        exit()
