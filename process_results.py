import json
import sys

if len(sys.argv) != 2:
    print("Usage: python script.py <logfile>")
    sys.exit(1)

log_filename = sys.argv[1]

instances = []
results = {}
total_time = 0

with open(log_filename, "r") as file:
    for line in file:
        entry = json.loads(line.strip())

        instance = entry["Instance"]
        time = entry["Time"]
        result = entry["Result"]

        if instance not in instances:
            instances.append(instance)

        if time == "--":
            formatted_result = "-- [300]"
            total_time += 300
        else:
            formatted_result = f"{result} [{time}]"
            total_time += float(time)

        results[instance] = formatted_result

max_length = max(len(instance) for instance in instances)

print(f"{'Total Time:':<{max_length}} {total_time}")
for instance in instances:
    print(f"{instance:<{max_length}} {results.get(instance, '-- [300]')}")