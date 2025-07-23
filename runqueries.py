import subprocess

#DATA_PATH = "/opt/tpch-pqlite/sf10"
DATA_PATH = " "
query_ids = [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 14, 17, 18, 19,20,21]

failed_builds = []
failed_runs = []
successful_times = {}

for i in query_ids:
    qid = f"{i:02d}"
    query_name = f"tpch-q{qid}"
    exe_path = f"queries/executables/{query_name}.out"

    print(f"\n==== Building {query_name} ====")
    res = subprocess.run(["make", query_name, "target=release","INPUT_MODE=2" ])
    if res.returncode != 0:
        print(f"❌ Build failed for {query_name}")
        failed_builds.append(query_name)
        continue

    
    print(f"==== Running {query_name} ====")

    # Prepare command
    cmd = [exe_path]
    if DATA_PATH.strip():  # Only add if not empty or whitespace
        cmd.append(DATA_PATH)

    # Run the subprocess
    res = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)

    # Check for errors
    if res.returncode != 0:
        print(f"❌ Execution failed for {query_name}")
        failed_runs.append(query_name)
        continue

    # Parse output to get last "time sec" value
    output_lines = res.stdout.strip().split("\n")
    for line in reversed(output_lines):
        if line.strip() and "time sec" not in line:
            try:
                time_sec = float(line.split(",")[3].strip())
                successful_times[query_name] = time_sec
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

print("====================")
