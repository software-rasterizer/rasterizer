import os
import platform
import time
from typing import Any

import numpy as np


class Aggregator:
    def __init__(self):
        self.results = {}

    @staticmethod
    def to_csv(data: dict[str, Any], benchmark_name: str):
        csvs = {
            "ft": "model_name,avg,max,min,p50,p95,p99,avg_cv,worst_max,n_runs\n",
            "cpu": "model_name,avg,max,min,p50,p95,p99,avg_cv,worst_max,n_runs\n",
            "mem": "model_name,avg,max,min,p50,p95,p99,avg_cv,worst_max,n_runs\n"
        }

        for model, model_stats in data.items():
            if model == "meta": continue  # skip metadata
            for stat, stats in model_stats.items():
                if stat != "frame_hash":
                    csvs[stat] += f"{model}," + ",".join(str(e) for e in stats.values()) + "\n"

        with open(f"samples/{time.strftime("%Y%m%d-%H%M")}-{benchmark_name}-frametime.csv", "w") as f:
            f.write(csvs["ft"])
        with open(f"samples/{time.strftime("%Y%m%d-%H%M")}-{benchmark_name}-cpu.csv", "w") as f:
            f.write(csvs["cpu"])
        with open(f"samples/{time.strftime("%Y%m%d-%H%M")}-{benchmark_name}-mem.csv", "w") as f:
            f.write(csvs["mem"])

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
                    if metric_name not in metrics and metric_name != "frame_hash":
                        metrics[metric_name] = {
                            stat: [] for stat in ("avg", "max", "min", "p50", "p95", "p99")
                        }

                    # check if frame_hash matches previous runs
                    if metric_name == "frame_hash":
                        if metric_name not in metrics:
                            metrics[metric_name] = []
                        else:
                            if len(metrics[metric_name]) > 0:
                                if metrics[metric_name][len(metrics[metric_name])-1] != stats:
                                    print(f"Hash mismatch on {run_id} for model {model_id}.")

                        metrics[metric_name].append(stats)
                    else:
                        for stat_name, value in stats.items():
                            metrics[metric_name][stat_name].append(value)

            agg_results[model_id] = {}

            for metric, stats in metrics.items():
                if metric == "frame_hash": continue
                agg_results[model_id][metric] = {
                    "avg": np.median(stats["avg"]),
                    "max": np.median(stats["max"]),
                    "min": np.median(stats["min"]),
                    "p50": np.median(stats["p50"]),
                    "p95": np.median(stats["p95"]),
                    "p99": np.median(stats["p99"]),
                    "avg_cv": np.std(stats["avg"]) / np.mean(stats["avg"]),
                    "worst_max": np.max(stats["max"]),
                    "n_runs": len(stats["avg"])
                }

            agg_results[model_id]["frame_hash"] = metrics["frame_hash"]

        agg_results["meta"] = {
            "cpu_count": os.cpu_count(),
            "cpu": platform.processor(),
            "architecture": platform.architecture(),
            "system": platform.system()
        }

        return agg_results

    def fetch_all(self):
        return self.results
