import json
import os.path
import time
from typing import Any

import colorama
from alive_progress import alive_bar
from colorama import Fore

from benchmarking import Benchmarker
from config import load_config
from constants import get_constants
from data import Aggregator


colorama.init()
constants = get_constants()


# not so great code
if __name__ == '__main__':
    try:
        try:
            config: dict[str, Any] = load_config()
            scenarios: dict[str, Any] = config["scenarios"]
            runs_per_scenario: int = config["runs_per_scenario"]
            run_time: int = config["run_time"]
            spinup_time: int = config["spinup_time"]
            executable_path: str = config["executable_path"]

        except KeyError:
            print(f"{Fore.RED}Misformatted JSON config, exiting{Fore.RESET}")
            exit()

        constants.PROCESS_TIMEOUT = run_time

        # create samples dir
        if not os.path.exists(os.path.join(os.getcwd(), "samples")):
            os.mkdir(os.path.join(os.getcwd(), "samples"))

        benchmark_name = input("Enter benchmark name: ")

        aggregator = Aggregator()

        # benchmark
        with alive_bar(len(scenarios) * runs_per_scenario) as bar:
            bar.text("Loading benchmarks...")

            for i in range(runs_per_scenario):
                for scen in scenarios.values():
                    bar.text(f"Benchmarking scenario {scen["name"]} (Run: {i + 1})...")

                    benchmarker = Benchmarker()
                    results = benchmarker.start(executable_path, scen["command_args"], spinup_time)

                    if not results:
                        print(f"Benchmarks for {scen["name"]} (Run: {i + 1}) failed.")
                    else:
                        aggregator.record_result(i, scen["name"].lower(), results)

                    bar()

            bar.text("Benchmarks completed.")
            print(f"{Fore.GREEN}Benchmarks finished successfully.{Fore.RESET}")

        benchmarks = aggregator.average_all()
        with open(f"samples/{time.strftime("%Y%m%d-%H%M")}-{benchmark_name}-results.json", "w") as f:
            json.dump(benchmarks, f)
        aggregator.to_csv(benchmarks, benchmark_name)

    except KeyboardInterrupt:
        print(f"{Fore.RED}Benchmarks canceled, results have been partially saved.{Fore.RESET}")
        exit()
