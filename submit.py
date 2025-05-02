import hashlib
import re
import csv
import sys
import os
import requests
import subprocess
from io import StringIO

url = 'https://hpqp-leaderboard.dis.cit.tum.de/upload'

def extract_personal_info(md_text):
    fields = {
        "matriculation_number": r"-\s*Matriculation number:\s*(.*)",
        "alias": r"-\s*Leaderboard alias:\s*(.*)"
    }

    result = {}
    for field, pattern in fields.items():
        match = re.search(pattern, md_text, re.IGNORECASE)
        result[field] = match.group(1).strip() if match else ""

    return result

def clean_whitespaces(s):
    return re.sub(r"[ \t\r\f\v]+", "", s)

def compute_script_hash():
    path = os.path.abspath(__file__)
    with open(path, "rb") as f:
        source = f.read()
    return hashlib.sha256(source).hexdigest()

if __name__ == "__main__":
    if len(sys.argv) != 3:
        print("Usage: python submit.py <query-name> <input-location>")
        sys.exit(1)

    # parse README.md for personal information
    try:
        with open("README.md", encoding="utf-8") as f:
            readme_text = f.read()
            personal_info = extract_personal_info(readme_text)
    except:
        print('Could not parse personal information')
        exit(1)

    # run compiled query and extract result
    try:
        executable = './queries/executables/' + sys.argv[1] + '.out'
        result = subprocess.run([executable, sys.argv[2]], stdout=subprocess.PIPE)
        csv_data = clean_whitespaces(result.stdout.decode("utf-8"))
        reader = csv.DictReader(StringIO(csv_data))
        rows = list(reader)

        if rows[0]['workload'] != 'SF100':
            print('Did not run on SF100')
            sys.exit(1)
        runtime = rows[-1]['timesec']
        
    except:
        print('Could not measure runtime. Make sure ' + executable + ' exists and does not crash')
        sys.exit(1)

    payload = {
        'username': personal_info['alias'],
        'matriculation_number': personal_info['matriculation_number'],
        'query': sys.argv[1],
        'time': runtime,
        'hash': compute_script_hash()
    }
    response = requests.post(url, json=payload)
    if response.status_code == 200:
        print('Registered a runtime of ' + payload['time'] + ' on query ' + payload['query'] + ' for ' + payload['username'])
    elif response.status_code == 401:
        print('Don`t tamper with the submission script!')
    else:
        print('Could not reach leaderboard. Make sure you are in the TUM VPN')