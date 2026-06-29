from enum import Enum
from hashlib import sha256
import struct

MAGIC = b"MITM"
VERSION = b"2.12.1"


class PacketType(Enum):
    CREATE_SESSION = 1
    VALIDATE_BLOCK = 2
    GET_NEXT_BLOCK_INDEX = 3
    CREATE_SESSION_RESPONSE = 4
    VALIDATE_BLOCK_RESPONSE = 5
    GET_NEXT_BLOCK_INDEX_RESPONSE = 6
    ERROR = 7


class HeaderBuilder:
    def payload_length(self, length: int) -> "HeaderBuilder":
        self._payload_length = length
        return self

    def session_token(self, token: bytes) -> "HeaderBuilder":
        self._session_token = token
        return self

    def packet_number(self, number: int) -> "HeaderBuilder":
        self._packet_number = number
        return self

    def packet_type(self, type: PacketType) -> "HeaderBuilder":
        self._packet_type = type
        return self

    def checksums(self, payload: bytes) -> "HeaderBuilder":
        self._payload_checksum = int.from_bytes(sha256(payload).digest(), "big")

        header_bytes = (
            MAGIC
            + struct.pack(">I", self._payload_length)
            + VERSION.ljust(8, b"\x00")
            + struct.pack(">I", self._packet_type.value)
            + self._session_token
            + struct.pack(">I", self._packet_number)
            + self._payload_checksum.to_bytes(32, "big")
        )
        self._header_checksum = int.from_bytes(sha256(header_bytes).digest(), "big")
        return self

    def build(self) -> "Header":
        return Header(
            self._payload_length,
            self._session_token,
            self._packet_number,
            self._packet_type,
            self._payload_checksum,
            self._header_checksum,
        )


class Header:
    def __init__(
        self,
        payload_length: int,
        session_token: bytes,
        packet_number: int,
        packet_type: PacketType,
        checksum: int = 0,
        header_checksum: int = 0,
    ):
        self.magic: bytes = MAGIC
        self.version: bytes = VERSION
        self.session_token: bytes = session_token
        self.packet_type: PacketType = packet_type
        self.packet_number: int = packet_number
        self.payload_length: int = payload_length
        self.payload_checksum: int = checksum
        self.header_checksum: int = header_checksum
        self.validate_header_checksum()

    def validate_header_checksum(self):
        calculated_header_checksum = int.from_bytes(
            sha256(self.to_bytes()[:-32]).digest(), "big"
        )
        if (
            self.header_checksum != 0
            and self.header_checksum != calculated_header_checksum
        ):
            raise ValueError("Invalid header checksum")

    @classmethod
    def from_bytes(cls, data):
        if len(data) < cls.size():
            raise ValueError("Data too short to be a valid header")
        magic = data[0:4]
        if magic != MAGIC:
            raise ValueError("Invalid magic number")
        payload_length = struct.unpack(">I", data[4:8])[0]
        version = data[8:16]
        if version != VERSION.ljust(8, b"\x00"):
            raise ValueError("Unsupported version")
        packet_type = struct.unpack(">I", data[16:20])[0]
        session_token = data[20:36]
        packet_number = struct.unpack(">I", data[36:40])[0]
        checksum = int.from_bytes(data[40:72], "big")
        header_checksum = int.from_bytes(data[72:104], "big")
        header: Header = cls(
            payload_length,
            session_token,
            packet_number,
            PacketType(packet_type),
            checksum,
            header_checksum,
        )
        return header

    def to_bytes(self):
        return (
            self.magic
            + struct.pack(">I", self.payload_length)
            + self.version.ljust(8, b"\x00")
            + struct.pack(">I", self.packet_type.value)
            + self.session_token
            + struct.pack(">I", self.packet_number)
            + self.payload_checksum.to_bytes(32, "big")
            + self.header_checksum.to_bytes(32, "big")
        )

    @classmethod
    def size(cls):
        return 4 + 4 + 8 + 4 + 16 + 4 + 32 + 32

    def calculate_checksum(cls, payload: bytes) -> int:
        return int.from_bytes(sha256(payload).digest(), "big")


class Packet:
    def __init__(self, header: Header, payload: bytes):
        self.header: Header = header
        self.payload: bytes = payload
        self.validate_payload_checksum()

    def validate_payload_checksum(self):
        calculated_payload_checksum = int.from_bytes(
            sha256(self.payload).digest(), "big"
        )
        if (
            self.header.payload_checksum != 0
            and self.header.payload_checksum != calculated_payload_checksum
        ):
            raise ValueError("Invalid payload checksum")

    def to_bytes(self):
        return self.header.to_bytes() + self.payload
