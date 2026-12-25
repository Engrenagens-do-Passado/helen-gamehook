#!/usr/bin/env python3
"""Launch one Proton command with a private, short-lived HelenHook worker broker."""
import argparse
import contextlib
import hashlib
import hmac
import os
from pathlib import Path
import secrets
import select
import socket
import subprocess
import sys
import threading


def receive_exact(connection, count):
    """Consume a fixed-size credential without accepting partial authentication."""
    data = bytearray()
    while len(data) < count:
        part = connection.recv(count - len(data))
        if not part:
            raise ConnectionError("Client closed during authentication")
        data.extend(part)
    return bytes(data)


@contextlib.contextmanager
def isolated_worker(image):
    """Bind only the approved snapshot and give the interpreter two pipes, never the listener."""
    with os.fdopen(os.memfd_create("HelenLiveWorker"), "w+b") as snapshot:
        snapshot.write(image)
        snapshot.seek(0)
        command = [
            "/usr/bin/prlimit", "--core=0", "--as=134217728", "--", "/usr/bin/bwrap",
            "--unshare-all", "--unshare-user", "--disable-userns", "--die-with-parent",
            "--new-session", "--clearenv", "--cap-drop", "ALL", "--perms", "0555",
            "--ro-bind-data", str(snapshot.fileno()), "/worker", "--remount-ro", "/", "--", "/worker"
        ]
        with subprocess.Popen(command, env={}, pass_fds=(snapshot.fileno(),), stdin=subprocess.PIPE,
                              stdout=subprocess.PIPE, bufsize=0) as worker:
            try:
                yield worker
            finally:
                if worker.poll() is None:
                    worker.terminate()
                    try:
                        worker.wait(timeout=2)
                    except subprocess.TimeoutExpired:
                        worker.kill()
                        worker.wait()


def relay(connection, worker, stopping):
    """Forward one channel with bounded buffers, detect death even at idle and attest clean exit."""
    os.set_blocking(worker.stdin.fileno(), False)
    pending = bytearray()
    connection.settimeout(2)
    while not stopping.is_set():
        reads = [worker.stdout]
        if len(pending) < 8192:
            reads.append(connection)
        ready, writable, _ = select.select(reads, [worker.stdin] if pending else [], [], 0.2)
        if worker.stdout in ready:
            reply = worker.stdout.read(4096)
            if not reply:
                if worker.wait(timeout=2) != 0:
                    raise RuntimeError("Linux worker terminated unsuccessfully")
                connection.sendall(b"EXIT")
                return
            connection.sendall(reply)
        if connection in ready:
            data = connection.recv(4096)
            if not data:
                return
            pending.extend(data)
        if writable:
            sent = worker.stdin.write(pending)
            if sent:
                del pending[:sent]


def serve(connection, client_key, server_key, image, digest, stopping):
    """Authenticate each side with a different launch capability before accepting a script."""
    with connection:
        try:
            connection.settimeout(3)
            if not hmac.compare_digest(receive_exact(connection, 64), client_key):
                raise PermissionError("Invalid launch capability")
            connection.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            with isolated_worker(image) as worker:
                connection.sendall(server_key + digest)
                relay(connection, worker, stopping)
        except (OSError, RuntimeError, subprocess.SubprocessError) as error:
            print(f"HelenHook broker: {error}", file=sys.stderr, flush=True)


def run(command, worker_path, expected):
    """Keep an immutable approved image and a loopback listener only for the wrapped command lifetime."""
    with worker_path.open("rb") as stream:
        image = stream.read(64 * 1024 * 1024 + 1)
    digest = hashlib.sha256(image).hexdigest().upper()
    if not image or len(image) > 64 * 1024 * 1024 or not hmac.compare_digest(digest, expected.upper()):
        raise ValueError("Unapproved Linux worker image")
    client = secrets.token_hex(32)
    server = secrets.token_hex(32)
    stopping = threading.Event()
    sessions = []
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as listener:
        listener.bind(("127.0.0.1", 0))
        listener.listen(8)
        listener.settimeout(0.2)
        environment = os.environ.copy()
        environment["HELEN_PROTON_SESSION"] = f"{listener.getsockname()[1]}:{client}:{server}"
        try:
            with subprocess.Popen(command, env=environment) as game:
                try:
                    while game.poll() is None:
                        sessions = [thread for thread in sessions if thread.is_alive()]
                        try:
                            connection, _ = listener.accept()
                        except socket.timeout:
                            continue
                        if len(sessions) >= 8:
                            connection.close()
                            continue
                        thread = threading.Thread(target=serve, args=(connection, client.encode(), server.encode(),
                                                                    image, digest.encode(), stopping))
                        sessions.append(thread)
                        thread.start()
                    return game.returncode
                finally:
                    stopping.set()
                    if game.poll() is None:
                        game.terminate()
                        try:
                            game.wait(timeout=5)
                        except subprocess.TimeoutExpired:
                            game.kill()
        finally:
            stopping.set()
            for thread in sessions:
                thread.join()


def main():
    """Require an explicit pinned worker and a real command, including Steam's expanded launch command."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--worker", required=True, type=Path)
    parser.add_argument("--sha256", required=True)
    parser.add_argument("command", nargs=argparse.REMAINDER)
    args = parser.parse_args()
    if len(args.command) < 2 or args.command[0] != "--":
        parser.error("supply -- followed by the Proton command")
    return run(args.command[1:], args.worker, args.sha256)


if __name__ == "__main__":
    sys.exit(main())
