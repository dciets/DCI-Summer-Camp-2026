# FLAG DCI{4-6f9ebb47-f2a4-41bb-a8b4-ff080705787e}
from socket import socket
import struct
import os
import psycopg

DB_SERVER_CONNECTION_STRING = f"host={os.getenv('DB_SERVER_HOST', 'db_server')} port={os.getenv('DB_SERVER_PORT', '5432')} dbname={os.getenv('DB_NAME', 'app_db')} user={os.getenv('DB_USER', 'app_user')} password={os.getenv('DB_PASSWORD', 'password')}"
superuser_token = None
db_conn = None

class Response:
    def __init__(self, success, data=None, error_message=None):
        self.success = success
        self.data = data
        self.error_message = error_message


def handle_client(client_socket, client_addr):
    try:
        print(f"[*] Client connected: {client_addr}")

        while True:
            data = client_socket.recv(1024)
            if not data:
                break

            command = data.decode("utf-8", errors="ignore").strip()
            print(f"[*] Received command: {command}")

            command_parts = command.split()
            if not command_parts:
                send_response(client_socket, b"[ERROR] EMPTY_COMMAND")
                continue

            command = command_parts[0]
            print(f"[*] Parsed command: {command}, parts: {command_parts}")
            response = None
            match command:
                case "HEALTH_CHECK":
                    response = handle_health_check()
                case "SQL":
                    response = handle_sql_command(command_parts)
                case "SUPERUSER":
                    response = handle_superuser_command(command_parts)
                case _:
                    response = b"[ERROR] INVALID_COMMAND"

            send_response(client_socket, response)
            print(
                f"[*] Sent response: {response[:50]}{'...' if len(response) > 50 else ''}"
            )
            print(f"[*] Sent response of size {len(response)} bytes")

    except Exception as e:
        print(f"[!] Error handling client: {e}")
    finally:
        client_socket.close()
        print(f"[*] Client disconnected: {client_addr}")


def handle_sql_command(command_parts):
    if len(command_parts) < 2:
        return b"[ERROR] MISSING_SQL_QUERY"

    sql_query = " ".join(command_parts[1:])
    response = query(sql_query)
    if not response.success:
        return f"[ERROR] NANOCONTROL SERVER: {response.error_message}".encode("utf-8")
    return response.data["output"]


def handle_superuser_command(command_parts):
    #TODO: Implement superuser commands
    pass

def send_response(client_socket, response_data):
    print(
        f"[*] Response Data: {response_data[:50]}{'...' if len(response_data) > 50 else ''} (size: {len(response_data)} bytes)"
    )
    if isinstance(response_data, str):
        response_data = response_data.encode("utf-8")

    size = len(response_data) + 1
    response_data += bytes((0,))
    size_bytes = struct.pack("<I", size)
    client_socket.sendall(size_bytes + response_data)


def format_table(description, rows):
    if not description:
        return ""

    headers = [column.name for column in description]
    string_rows = [
        ["" if value is None else str(value) for value in row]
        for row in rows
    ]
    widths = [
        max(len(header), *(len(row[index]) for row in string_rows))
        for index, header in enumerate(headers)
    ]

    top_border = "┌" + "┬".join("─" * (width + 2) for width in widths) + "┐"
    separator = "├" + "┼".join("─" * (width + 2) for width in widths) + "┤"
    bottom_border = "└" + "┴".join("─" * (width + 2) for width in widths) + "┘"
    header_row = "│ " + " │ ".join(
        header.ljust(widths[index]) for index, header in enumerate(headers)
    ) + " │"
    body_rows = [
        "│ " + " │ ".join(
            value.ljust(widths[index]) for index, value in enumerate(row)
        ) + " │"
        for row in string_rows
    ]

    table = [top_border, header_row, separator, *body_rows, bottom_border]
    return "\n".join(table)


def query(sql_query) -> Response:
    try:
        with db_conn.cursor() as cursor:
            cursor.execute(sql_query)
            db_conn.commit()
            if cursor.description:
                result = cursor.fetchall()
                return Response(True, data={"output": format_table(cursor.description, result)})
            return Response(True, data={"output": "Query executed successfully"})
    except Exception as e:
        print(f"[!] Database query error: {e}")
        db_conn.rollback()
        return Response(False, error_message=str(e))


def control_server_get(endpoint="/api/healthcheck", params=None) -> Response:
    #TODO: Implement control server GET requests
    #TODO: Make sure to block access to /docs endpoint
    pass


def handle_health_check():
    return b"OK"


def run_server(host, port):
    server_socket = socket()

    try:
        server_socket.bind((host, port))
        server_socket.listen(5)
        print(f"[+] Server listening on {host}:{port}")

        while True:
            client_socket, client_addr = server_socket.accept()
            handle_client(client_socket, client_addr)
    except KeyboardInterrupt:
        print("\n[+] Server shutting down...")
    except Exception as e:
        print(f"[!] Server error: {e}")
    finally:
        server_socket.close()


if __name__ == "__main__":
    db_conn = psycopg.connect(DB_SERVER_CONNECTION_STRING)
    run_server(os.getenv("HOST", "0.0.0.0"), int(os.getenv("PORT", 9000)))
