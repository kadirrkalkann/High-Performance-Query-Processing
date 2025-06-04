import subprocess

DATA_PATH = "/opt/tpch-hpqp/sf1"
query_ids = [1,2, 3, 4, 5, 6, 7, 8, 9, 10,12, 14, 17, 18, 19, 20, 21]  # Excludes 2 and 7 ve 17 innerjoin map veya groupbydan sonra geldipi için patlıyor



  
failed_builds = []
failed_runs = []

for i in query_ids:
    qid = f"{i:02d}"
    query_name = f"tpch-q{qid}"
    exe_path = f"queries/executables/{query_name}.out"

    print(f"\n==== Building {query_name} ====")
    res = subprocess.run(["make", query_name])
    if res.returncode != 0:
        print(f"❌ Build failed for {query_name}")
        failed_builds.append(query_name)
        continue

    print(f"==== Running {query_name} ====")
    res = subprocess.run([exe_path, DATA_PATH])
    if res.returncode != 0:
        print(f"❌ Execution failed for {query_name}")
        failed_runs.append(query_name)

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

print("====================")