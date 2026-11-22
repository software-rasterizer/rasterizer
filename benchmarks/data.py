from typing import Any

import numpy as np


class Aggregator:
    def __init__(self):
        self.results = {}

    def record_result(self, run_id: int, model_id: str, results: list | dict[str, Any]):
        if not model_id in self.results:
            self.results[model_id] = {}

        self.results[model_id][run_id] = results

    def average_all(self):
        """
        return the average of all stats across runs
        :return:
        """

        agg_results = {}
        for model_id, runs in self.results.items():
            metrics = {}

            for run_id, run_stats in runs.items():
                for metric_name, stats in run_stats.items():

                    if metric_name not in metrics:
                        metrics[metric_name] = {
                            stat: [] for stat in ("avg", "max", "min", "p95", "p99")
                        }

                    for stat_name, value in stats.items():
                        metrics[metric_name][stat_name].append(value)

            agg_results[model_id] = {}

            for metric, stats in metrics.items():
                agg_results[model_id][metric] = {
                    "avg": np.mean(stats["avg"]),
                    "max": np.mean(stats["max"]),
                    "min": np.mean(stats["min"]),
                    "p95": np.mean(stats["p95"]),
                    "p99": np.mean(stats["p99"]),
                }

        return agg_results

    def fetch_all(self):
        return self.results
