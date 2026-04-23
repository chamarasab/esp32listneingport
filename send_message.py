#!/usr/bin/env python3
import argparse
import json
import urllib.request
import urllib.error


def send_message(url: str, message: str) -> None:
    payload = {"message": message}
    data = json.dumps(payload).encode("utf-8")

    req = urllib.request.Request(
        url,
        data=data,
        headers={"Content-Type": "application/json"},
        method="POST",
    )

    try:
        with urllib.request.urlopen(req, timeout=10) as resp:
            body = resp.read().decode("utf-8", errors="replace")
            print(f"HTTP {resp.status}")
            print(body)
    except urllib.error.HTTPError as e:
        err_body = e.read().decode("utf-8", errors="replace")
        print(f"HTTP {e.code}")
        print(err_body)
    except urllib.error.URLError as e:
        print(f"Request failed: {e}")


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Send a JSON message to ESP32 endpoint"
    )
    parser.add_argument(
        "--host",
        required=True,
        help="ESP32 IP address, e.g. 192.168.1.50",
    )
    parser.add_argument(
        "--port",
        type=int,
        default=8080,
        help="ESP32 listening port (default: 8080)",
    )
    parser.add_argument(
        "--endpoint",
        default="/notify",
        help="HTTP endpoint path (default: /notify)",
    )
    parser.add_argument(
        "--message",
        default="transaction received success",
        help='Message to send (default: "transaction received success")',
    )

    args = parser.parse_args()

    endpoint = args.endpoint
    if not endpoint.startswith("/"):
        endpoint = "/" + endpoint

    url = f"http://{args.host}:{args.port}{endpoint}"
    print(f"Sending to {url}")
    send_message(url, args.message)


if __name__ == "__main__":
    main()
