import json
import os.path
from json import JSONDecodeError
from typing import Any

from colorama import Fore


def load_config() -> dict[str, Any]:
    """
    load config data

    :return:
    """

    try:
        with open(os.path.join(os.getcwd(), "benchmarks", "config.json")) as f:
            data = json.load(f)
            print(f"{Fore.GREEN}Config loaded{Fore.RESET}")
    except JSONDecodeError:
        print(f"{Fore.RED}Invalid JSON provided in config.json{Fore.RESET}")

    return data
