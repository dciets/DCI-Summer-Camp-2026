import requests
import argparse
import re
import sys

parser = argparse.ArgumentParser()
parser.add_argument("url", help="CTFd URL")
parser.add_argument("password", help="Admin password")
s = requests.Session()
args = parser.parse_args()
url = args.url.rstrip("/")

page = s.get(url + "/login")
page.raise_for_status()

nonce_match = re.search(r'name="nonce" type="hidden" value="([^"]+)"', page.text)
if not nonce_match:
    sys.exit("Could not find login CSRF nonce")

nonce = nonce_match.group(1)
data = {
    "name": "admin",
    "password": args.password,
    "nonce": nonce,
    "_submit": "Submit"
}

res = s.post(url + "/login", data=data)
if res.status_code != 200:
    sys.exit(f"Login request failed with HTTP {res.status_code}:\n{res.text}")

if "/login" in res.url:
    sys.exit("Login failed. Check the admin password.")

api_nonce_match = re.search(r'[\'"]csrfNonce[\'"]:\s*"([^"]+)"', res.text)
api_nonce = api_nonce_match.group(1) if api_nonce_match else nonce

res = s.post(
    url + "/api/v1/tokens",
    headers={"CSRF-Token": api_nonce},
    json={"description": "", "expiration": "2029-01-01"},
)

try:
    body = res.json()
except requests.JSONDecodeError:
    sys.exit(f"Token request failed with non-JSON HTTP {res.status_code}:\n{res.text}")

if body.get("success"):
    print(body["data"]["value"])
else:
    sys.exit(f"Token request failed with HTTP {res.status_code}:\n{body}")
