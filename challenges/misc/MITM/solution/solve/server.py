import os
import socket
import struct
import threading

from network import HeaderBuilder, PacketType
from network import Header
from network import Packet
from interface import CryptoServerInterface
from sessions import SessionManager

_counter = 0
_counter2 = 0


class ClientTCPServer:
    def __init__(self, host, port):
        self.host = host
        self.port = port
        self.sessions = SessionManager()
        self.crypto_interface = CryptoServerInterface(self.sessions)
        self.client_threads = []
        self.server_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.server_socket.bind((self.host, self.port))
        self.server_socket.listen(5)
        print(f"Server listening on {self.host}:{self.port}")

    def start(self):
        while True:
            client_socket, addr = self.server_socket.accept()
            print(f"Connection from {addr}")
            client_thread = threading.Thread(
                target=self.handle_client,
                args=(client_socket,),
                daemon=True,
            )
            client_thread.start()
            self.client_threads.append(client_thread)

    def handle_client(self, client_socket: socket.socket):
        try:
            client_socket.settimeout(5)
            while True:
                try:
                    header_data = b""
                    while len(header_data) < Header.size():
                        chunk = client_socket.recv(Header.size() - len(header_data))
                        if not chunk:
                            break
                        header_data += chunk
                    if not header_data:
                        break

                    header: Header = Header.from_bytes(header_data)
                    payload_data = b""
                    while len(payload_data) < header.payload_length:
                        chunk = client_socket.recv(
                            header.payload_length - len(payload_data)
                        )
                        if not chunk:
                            break
                        payload_data += chunk
                    if len(payload_data) != header.payload_length:
                        self.send_packet(
                            client_socket,
                            self.error_packet("Incomplete payload received"),
                        )
                        break
                    self.dispatch(client_socket, header, payload_data)
                except socket.timeout:
                    self.send_packet(
                        client_socket, self.error_packet("Socket recv timeout")
                    )
                    break
                except ValueError as e:
                    print(f"Error, invalid header received [{e}]")
                    self.send_packet(client_socket, self.error_packet(str(e)))
                    continue
        except Exception as e:
            print(f"Error handling client: {e}")
        finally:
            client_socket.close()

    def dispatch(self, client_socket: socket.socket, header: Header, payload: bytes):
        print(f"PACKET TYPE: {header.packet_type}")
        match header.packet_type:
            case PacketType.CREATE_SESSION:
                response_packet = self.session_created_packet(header)
                self.send_packet(client_socket, response_packet)
            case PacketType.VALIDATE_BLOCK:
                response_packet = self.validate_block_packet(header, payload)
                self.send_packet(client_socket, response_packet)
            case PacketType.GET_NEXT_BLOCK_INDEX:
                response_packet = self.get_next_block_index_packet(header)
                self.send_packet(client_socket, response_packet)
            case PacketType.ERROR:
                raise Exception(f"Received error packet")
            case _:
                self.send_packet(
                    client_socket, self.error_packet("Unknown packet type")
                )

    def send_packet(self, client_socket: socket.socket, packet: Packet):
        client_socket.sendall(packet.to_bytes())

    def error_packet(self, error_message: str) -> Packet:
        header = HeaderBuilder()
        header.payload_length(len(error_message))
        header.session_token(b"\x00" * 16)
        header.packet_number(0)
        header.packet_type(PacketType.ERROR)
        header.checksums(error_message.encode())
        return Packet(header.build(), error_message.encode())

    def session_created_packet(self, request_header: Header) -> Packet:
        session_data = self.crypto_interface.create_session()
        if "session_id" not in session_data:
            return self.error_packet("Failed to create session")
        session_token = session_data["session_id"]
        payload = session_data["initial_block"].encode()
        header = HeaderBuilder()
        header.payload_length(len(payload))
        header.session_token(bytes.fromhex(session_token))
        header.packet_number(request_header.packet_number + 1)
        header.packet_type(PacketType.CREATE_SESSION_RESPONSE)
        header.checksums(payload)
        return Packet(header.build(), payload)

    def get_next_block_index_packet(self, request_header: Header) -> Packet:
        session_id = request_header.session_token.hex()
        session_data = self.sessions.get_session(session_id)
        if not session_data:
            return self.error_packet("Session not found")
        if not session_data["blocks_order"]:
            return self.error_packet("No more blocks expected for this session")
        next_index = session_data["blocks_order"][0]
        payload = str(next_index).encode()
        header = HeaderBuilder()
        header.payload_length(len(payload))
        header.session_token(bytes.fromhex(session_id))
        header.packet_number(request_header.packet_number + 1)
        header.packet_type(PacketType.GET_NEXT_BLOCK_INDEX_RESPONSE)
        header.checksums(payload)
        return Packet(header.build(), payload)

    def validate_block_packet(self, request_header: Header, payload: bytes) -> Packet:
        session_id = request_header.session_token.hex()
        session_data = self.sessions.get_session(session_id)
        if not session_data:
            return self.error_packet("Session not found")

        global _counter
        global _counter2
        if _counter2 >= 1:
            new_payload = payload
        else:
            new_payload = payload[::-1]
        block_hex = new_payload.hex()
        print(f"Validating block for session {session_id} with block {block_hex}")
        response = self.crypto_interface.validate_block(session_id, block_hex)
        success = response["success"]
        if _counter > 50:
            _counter = 0
            _counter2 = 0
        if success:
            _counter = 0
            _counter2 += 1
            return self.valid_block_packet_response(
                response, session_data, request_header
            )

        if "INVALID BLOCK" in response.get("error", ""):
            if "Block mismatch at byte 1" in response["error"]:
                print(
                    f"NEW MISMATCH | BYTE : 0x{_counter.to_bytes(1, byteorder='big').hex()}"
                )
            else:
                _counter += 1

            response_payload = b"\0" + response["error"].encode()
            header = HeaderBuilder()
            header.payload_length(len(response_payload))
            header.session_token(bytes.fromhex(session_id))
            header.packet_number(request_header.packet_number + 1)
            header.packet_type(PacketType.VALIDATE_BLOCK_RESPONSE)
            header.checksums(response_payload)
            return Packet(header.build(), response_payload)

        return self.error_packet(
            response.get("error", "Unknown error during block validation")
        )

    def valid_block_packet_response(
        self, response: dict, session_data, request_header: Header
    ) -> Packet:
        session_id = session_data["session_id"]
        session_data["blocks_order"].pop(0)

        header = HeaderBuilder()
        header.session_token(bytes.fromhex(session_id))
        header.packet_number(request_header.packet_number + 1)
        header.packet_type(PacketType.VALIDATE_BLOCK_RESPONSE)

        if session_data["blocks_order"] == []:
            self.sessions.delete_session(session_id)
            if "flag" not in response:
                return self.error_packet("Flag not found in response")
            flag = response["flag"]
            response_payload = b"\2" + flag.encode()
            header.payload_length(len(response_payload))
            header.checksums(response_payload)
            return Packet(header.build(), response_payload)

        response_payload = b"\1"
        header.payload_length(len(response_payload))
        header.checksums(response_payload)
        return Packet(header.build(), response_payload)


if __name__ == "__main__":
    port = os.getenv("PORT", "8080")
    host = os.getenv("HOST", "localhost")
    server = ClientTCPServer(host=host, port=int(port))
    server.start()
