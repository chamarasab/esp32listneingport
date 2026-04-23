# ESP32 Endpoint Listener + Sender (Test Setup)

## Real-World Use Case

Case used for: in a bank branch, when a QR payment happened, the branch teller needed to verify whether the transaction is success / failed / connection failed.

Now the system includes a dedicated tone for success messages as well, so tellers can identify the state by sound without checking the screen every time.

This sample provides two programs:

1. `esp32_receiver_display.ino` (Program 2)
- Runs on ESP32
- Listens on `http://<esp32-ip>:8080/notify`
- Accepts POST JSON like:
  - `{ "message": "transaction received success" }`
- Displays the message on Serial Monitor and optional OLED

2. `send_message.py` (Program 1)
- Runs on your Mac
- Sends JSON message to ESP32 endpoint

## Program 2: ESP32 Listener

1. Open `esp32_receiver_display.ino` in Arduino IDE.
2. Set Wi-Fi credentials:
   - `WIFI_SSID`
   - `WIFI_PASS`
3. If you have SSD1306 OLED and required libraries installed:
   - Change `#define USE_OLED 0` to `#define USE_OLED 1`
4. Board: select your ESP32 board.
5. Upload sketch.
6. Open Serial Monitor at `115200` baud.
7. Note the IP shown as `ESP32 IP address`.

## Program 1: Sender from Mac

From this folder run:

```bash
python3 send_message.py --host <ESP32_IP>
```

Example:

```bash
python3 send_message.py --host 192.168.1.50
```

It sends this by default:

```json
{"message":"transaction received success"}
```

You can customize:

```bash
python3 send_message.py --host 192.168.1.50 --port 8080 --endpoint /notify --message "transaction received success"
```

## Quick Endpoint Test (optional)

You can also test with curl:

```bash
curl -X POST http://<ESP32_IP>:8080/notify \
  -H "Content-Type: application/json" \
  -d '{"message":"transaction received success"}'
```
