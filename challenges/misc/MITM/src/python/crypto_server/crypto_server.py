import os
import hmac
import hashlib
from fastapi import FastAPI, Request
from fastapi.responses import JSONResponse
from pydantic import BaseModel
import secrets

flag = os.getenv("FLAG", "DCI{fake_flag}")
app = FastAPI()
CHAIN_KEY = b"d055e8a6-05db-43f5-855e-88c36a382145"
CHAIN_SALT = b"6d4fad2f-a40c-4e70-a08c-a836849b3cc7"

MAX_MISSED_VALIDATIONS = 50

class SessionData(BaseModel):
    session_id: str
    data: dict


class CryptoServer:

    def __init__(self):
        self.sessions = {}

    def create_session(self):
        session_id = secrets.token_hex(16)
        data = {}
        data["session_id"] = session_id
        data["initial_block"] = secrets.token_bytes(64)
        data["blocks_order"] = scrambled_indexes(100)
        data["expected_blocks"] = [data["initial_block"][::-1], *generate_all_blocks(data["initial_block"], 99)]
        data["missed_validations"] = 0
        self.sessions[session_id] = data
        return JSONResponse(
            content={
                "success": True,
                "block": data["initial_block"].hex(),
                "block_order": data["blocks_order"],
                "session_id": session_id,
            }
        )

    def validate_block(self, body: dict):
        session_id = body.get("session_id")
        block = bytes.fromhex(body.get("block"))
        if session_id not in self.sessions:
            return JSONResponse(
                content={"success": False, "error": "Session not found"}
            )
        session_data = self.sessions[session_id]
        expected_block = session_data["expected_blocks"][
            session_data["blocks_order"][0]
        ]
        print(f"Validating block: {block.hex()}")
        print(f"Initial block: {session_data['initial_block'].hex()}")
        print(f"Expected block: {expected_block.hex()}")
        if block == expected_block:
            session_data["blocks_order"].pop(0)
            if session_data["blocks_order"] == []:
                del self.sessions[session_id]
                return JSONResponse(
                    content={
                        "success": True,
                        "message": "All blocks validated successfully.",
                        "flag": flag,
                    }
                )
            return JSONResponse(content={"success": True, "message": "Block validated"})
        session_data["missed_validations"] += 1
        if session_data["missed_validations"] > MAX_MISSED_VALIDATIONS:
            del self.sessions[session_id]
            return JSONResponse(
                content={
                    "success": False,
                    "error": "Session terminated due to too many validation failures",
                }
            )
        return JSONResponse(
            content={
                "success": False,
                "error": get_error_message(block, expected_block),
            }
        )


def generate_all_blocks(initial_block, count):
    blocks = []
    last_block = initial_block
    for _ in range(count):
        last_block = generate_next_block(last_block)
        blocks.append(last_block)
    return blocks


def get_error_message(received_block, expected_block):
    if len(received_block) != len(expected_block):
        return "INVALID BLOCK: Invalid block length"
    for i in range(len(received_block)):
        if received_block[i] != expected_block[i]:
            return f"INVALID BLOCK: Block mismatch at byte {i}"
    return "Unknown error"


def generate_next_block(block):
    if len(block) != 64:
        raise ValueError("Block must be exactly 64 bytes")

    stage1 = hmac.new(
        CHAIN_KEY, b"stage-1|" + CHAIN_SALT + block, hashlib.sha512
    ).digest()
    global printed
    stage2 = hashlib.blake2b(
        stage1 + block,
        key=CHAIN_KEY,
        digest_size=64,
        person=b"MITM_CHAIN_V1",
    ).digest()
    stage3 = hmac.new(
        CHAIN_KEY, b"stage-3|" + CHAIN_SALT + stage2 + block, hashlib.sha512
    ).digest()
    return stage3[::-1]


def scrambled_indexes(size):
    shuffled_list = [x + 1 for x in range(size - 1)]
    shuffled_list = secrets.SystemRandom().sample(shuffled_list, len(shuffled_list))
    shuffled_list.append(0)
    shuffled_list = shuffled_list[::-1]
    return shuffled_list


server = CryptoServer()


@app.post("/session")
async def create_session():
    return server.create_session()


@app.post("/validate_block")
async def validate_block(request: Request):
    body = await request.json()
    return server.validate_block(body)


if __name__ == "__main__":
    import uvicorn

    uvicorn.run(app, host="0.0.0.0", port=os.getenv("PORT", 8000))
