from requests import post
import os

from sessions import SessionManager

crypto_server_url = os.getenv("CRYPTO_SERVER_URL", "http://localhost:8000")


class CryptoServerInterface:
    def __init__(self, sessions: SessionManager):
        self.sessions = sessions

    def validate_block(self, session_id, block_hex):
        if not self.sessions.has(session_id):
            return {"success": False, "error": "Session not found"}
        r = post(
            f"{crypto_server_url}/validate_block",
            json={"session_id": session_id, "block": block_hex},
        )
        return r.json()

    def create_session(self):
        r = post(f"{crypto_server_url}/session")
        res = r.json()
        if not res["success"]:
            return res
        data = {}
        data["session_id"] = res["session_id"]
        data["initial_block"] = res["block"]
        data["blocks_order"] = res["block_order"]
        print(
            f"Created session {data['session_id']} with initial block {data['initial_block']} and blocks order {data['blocks_order']}"
        )
        self.sessions.set_session(data["session_id"], data)
        return data
