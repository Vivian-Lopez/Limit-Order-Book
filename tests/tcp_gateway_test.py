import select
import socket
import struct
import subprocess
import sys
import time


GATEWAY_ADDRESS = ("127.0.0.1", 9000)
SOCKET_TIMEOUT = 3
HEADER = struct.Struct("!BBH")
ACCEPTED = 2
FILL = 3
REJECTED = 4


def new_order(order_id, side, quantity, price=100):
    payload = struct.pack("!QBqq", order_id, side, price, quantity)
    return HEADER.pack(1, 1, len(payload)) + payload


def read_exact(client, size):
    data = bytearray()
    while len(data) < size:
        chunk = client.recv(size - len(data))
        if not chunk:
            raise AssertionError(f"Connection closed after {len(data)} of {size} bytes")
        data.extend(chunk)
    return data


def expect_reply(client, message_type, payload_format, expected_fields):
    header = HEADER.unpack(read_exact(client, HEADER.size))
    expected_header = (1, message_type, struct.calcsize(payload_format))
    if header != expected_header:
        raise AssertionError(f"Expected header {expected_header}, received {header}")

    fields = struct.unpack(payload_format, read_exact(client, header[2]))
    if fields != expected_fields:
        raise AssertionError(f"Expected fields {expected_fields}, received {fields}")


def connect_client(gateway):
    deadline = time.monotonic() + SOCKET_TIMEOUT
    while True:
        if gateway.poll() is not None:
            raise AssertionError(f"Gateway exited with status {gateway.returncode}")
        try:
            return socket.create_connection(GATEWAY_ADDRESS, timeout=SOCKET_TIMEOUT)
        except ConnectionRefusedError:
            if time.monotonic() >= deadline:
                raise
            time.sleep(0.02)


def finish_client(client):
    client.shutdown(socket.SHUT_WR)
    if client.recv(1) != b"":
        raise AssertionError("Expected the gateway to close the client connection")


def verify_gateway(gateway):
    with connect_client(gateway) as first_client:
        # Confirm this test's gateway accepted the socket before sending orders.
        ready, _, _ = select.select([gateway.stdout], [], [], SOCKET_TIMEOUT)
        if not ready or gateway.stdout.readline() != b"Client connected\n":
            raise AssertionError("The test gateway did not report accepting the client")

        resting_sell = new_order(101, side=2, quantity=10)
        first_client.sendall(resting_sell[:10])
        if select.select([first_client], [], [], 0.1)[0]:
            raise AssertionError("Gateway replied before the complete order arrived")
        first_client.sendall(resting_sell[10:])
        expect_reply(first_client, ACCEPTED, "!QQ", (101, 0))

        # Leave an incomplete header in the first connection's receive buffer.
        first_client.sendall(new_order(102, side=2, quantity=1)[:3])
        finish_client(first_client)

    with connect_client(gateway) as second_client:
        invalid_order = new_order(201, side=3, quantity=9, price=99)
        crossing_buy = new_order(202, side=1, quantity=4)
        second_client.sendall(invalid_order + crossing_buy)

        expect_reply(second_client, REJECTED, "!Q", (201,))
        expect_reply(second_client, ACCEPTED, "!QQ", (202, 1))
        expect_reply(second_client, FILL, "!QQqq", (101, 202, 100, 4))
        finish_client(second_client)


if __name__ == "__main__":
    with subprocess.Popen([sys.argv[1]], stdout=subprocess.PIPE) as gateway:
        try:
            verify_gateway(gateway)
        finally:
            if gateway.poll() is None:
                gateway.terminate()
            try:
                gateway.wait(timeout=SOCKET_TIMEOUT)
            except subprocess.TimeoutExpired:
                gateway.kill()
                gateway.wait()
