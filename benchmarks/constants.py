import psutil


# terrible config class
class Constants:
    PROCESS_TIMEOUT: int
    CORE_COUNT: int

    def __init__(self):
        self.PROCESS_TIMEOUT = 5
        self.CORE_COUNT = psutil.cpu_count(True) or 8


config = Constants()


def get_constants() -> Constants:
    return config
