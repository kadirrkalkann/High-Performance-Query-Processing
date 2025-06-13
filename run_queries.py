import subprocess

DATA_PATH = "/opt/tpch-hpqp/sf100"
query_ids = [1,2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 14, 17, 18, 19, 20, 21]

failed_builds = []
failed_runs = []
successful_times = {}
successful_capacities = {}

for i in query_ids:
    qid = f"{i:02d}"
    query_name = f"tpch-q{qid}"
    exe_path = f"queries/executables/{query_name}.out"

    print(f"\n==== Building {query_name} ====")
    res = subprocess.run(["make", query_name, "target=release" ])
    if res.returncode != 0:
        print(f"❌ Build failed for {query_name}")
        failed_builds.append(query_name)
        continue

    print(f"==== Running {query_name} ====")
    res = subprocess.run([exe_path, DATA_PATH], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    if res.returncode != 0:
        print(f"❌ Execution failed for {query_name}")
        failed_runs.append(query_name)
        continue

    # Parse output to get last "time sec" value and last capacity value
    output_lines = res.stdout.strip().split("\n")
    last_capacity = None
    for line in reversed(output_lines):
        if "capacity = " in line:
            try:
                last_capacity = int(line.split("=")[1].strip())
                break
            except (IndexError, ValueError):
                continue

    for line in reversed(output_lines):
        if line.strip() and "time sec" not in line:
            try:
                time_sec = float(line.split(",")[5])
                successful_times[query_name] = time_sec
                if last_capacity is not None:
                    successful_capacities[query_name] = last_capacity
                break
            except (IndexError, ValueError):
                continue

# Summary
print("\n====================")
if failed_builds:
    print("❌ Failed Builds:")
    for q in failed_builds:
        print(f"  - {q}")
else:
    print("✅ All queries built successfully.")

if failed_runs:
    print("\n❌ Failed Executions:")
    for q in failed_runs:
        print(f"  - {q}")
else:
    print("✅ All queries ran successfully.")

if successful_times:
    print("\n✅ Execution Times (time sec):")
    for q, t in successful_times.items():
        print(f"  - {q}: {t:.2f} sec")

if successful_capacities:
    print("\n✅ Hash Table Capacities:")
    for q, c in successful_capacities.items():
        print(f"  - {q}: {c}")

print("====================")