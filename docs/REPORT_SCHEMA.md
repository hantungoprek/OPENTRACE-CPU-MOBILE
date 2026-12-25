# Report Schema (`schema_version: "1.0"`)

Reports are stored offline as JSON files in app-private storage and can be exported as JSON or CSV with filenames based on `report_id` and timestamp (`opentrace_<reportId>_<timestamp>.json` / `.csv`).

## JSON Fields

- `schema_version`: `"1.0"`
- `report_id`: unique local report identifier
- `timestamp`: UTC ISO-8601 timestamp
- `app_version`: Flutter application version (`1.0.0+1`)
- `abi_version`: C ABI version (`1`)
- `profile_id`: `"opentrace_mobile_v1"`
- `profile_version`: `"1.0.0"`
- `mode`: `"quick"`, `"standard"`, or `"stress"`
- `mode_label`: human-readable label (appends `[MOCK]` for preview runs)
- `final_state`: engine final state string
- `complete`: boolean
- `is_mock`: boolean (true only for preview/mock repository results)
- `logical_processors`: detected logical processor count
- `multi_core_workers`: worker count used in multi-core phases
- `total_elapsed_ns`: total suite wall time in nanoseconds
- `sha_implementation`: `"portable_cpp20_fips180_4"`
- `device`: `{ os_name, os_version, device_model, architecture, cpu_model, logical_processors, total_ram_bytes, thermal_status }` (uses `"Unavailable"` when unknown)
- `warnings`: list of warning strings
- `error_message`: error detail string (empty on success)
- `phases`: array of workload/scope phase summaries containing `runs`, `valid_run_count`, `official_median_published`, `median_throughput`, `min_throughput`, `max_throughput`, `mean_throughput`, `cv_percent`, `median_secondary_throughput`, `throughput_unit`, `secondary_unit`
- `stress_samples`: array of `{ interval_index, elapsed_ns, throughput_value, operations_in_interval, throughput_unit }`

No `aggregate_score` field exists in JSON or CSV exports.

## CSV Columns

```text
report_id,timestamp,mode,is_mock,workload,core_scope,worker_count,run_index,valid,elapsed_ns,total_operations,throughput_value,throughput_unit,digest_or_checksum
```
