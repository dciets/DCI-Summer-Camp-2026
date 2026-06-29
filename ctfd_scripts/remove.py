import sys

from ctfcli.core.api import API


def decode_response(response, action):
    try:
        body = response.json()
    except ValueError:
        sys.exit(f"{action} failed with non-JSON HTTP {response.status_code}:\n{response.text}")

    if not response.ok or body.get("success") is False:
        sys.exit(f"{action} failed with HTTP {response.status_code}:\n{body}")

    return body


api = API()
challenges = []
page = 1

while True:
    body = decode_response(
        api.get("/api/v1/challenges", params={"view": "admin", "page": page}),
        "Challenge list request",
    )
    challenges.extend(body.get("data") or [])

    pagination = (body.get("meta") or {}).get("pagination") or {}
    pages = pagination.get("pages")
    if not pages or page >= pages:
        break

    page += 1

if not challenges:
    print("No challenges found.")
    raise SystemExit(0)

for challenge in challenges:
    challenge_id = challenge["id"]
    name = challenge.get("name", f"#{challenge_id}")
    print(f"Deleting {name} ({challenge_id})")
    decode_response(api.delete(f"/api/v1/challenges/{challenge_id}"), f"Delete challenge {name}")

print(f"Deleted {len(challenges)} challenge(s).")