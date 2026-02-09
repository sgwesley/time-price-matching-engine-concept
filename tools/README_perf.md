## Performance tester for UDP ingestion

### Overview
- `perf_tester.py` supports two modes:
  - `send`: send valid CSV messages at a controlled rate and report send throughput
  - `rtt`: send messages and wait for replies observed on your application's stdout to compute latency distribution

- Example: `python3 tools/perf_tester.py --mode rtt --host 127.0.0.1 --port 1234 --rate 10000 --duration 5 --app-path build/bin/app`


### Notes and cautions
- The tester embeds sequence and timestamp in the CSV `symbol` field to avoid breaking the basic CSV parser used by the app.

### Logging and output
- `rtt` mode computes latencies in microseconds and prints min/p50/p90/p99/max. Use `--duration` and `--rate` to control test length and load.
