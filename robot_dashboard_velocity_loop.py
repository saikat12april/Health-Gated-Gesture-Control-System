import json
import socket
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

# ============================================================
# ROBOT CONFIGURATION
# ============================================================

ROBOT_IP = "192.168.137.104" //change as your car ip
ROBOT_PORT = 1234

HOST = "127.0.0.1"
PORT = 8000

SEND_INTERVAL = 0.10

# ============================================================
# GLOBAL COMMAND
# ============================================================

current_command = "normal:0"
command_lock = threading.Lock()

udp_socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)


# ============================================================
# HTML DASHBOARD
# ============================================================

HTML = """
<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">

<title>Robot Control Dashboard</title>

<style>

body {
    margin: 0;
    padding: 20px;
    background: #111827;
    color: white;
    font-family: Arial, sans-serif;
    text-align: center;
}

.container {
    max-width: 600px;
    margin: auto;
    padding: 25px;
    background: #1f2937;
    border-radius: 18px;
}

h1 {
    margin-top: 0;
}

.status {
    background: #111827;
    padding: 15px;
    border-radius: 12px;
    margin-bottom: 20px;
    line-height: 1.8;
}

.speed {
    margin: 20px 0;
}

input[type=range] {
    width: 90%;
}

.speedValue {
    font-size: 25px;
    font-weight: bold;
    margin-top: 10px;
}

.controls {
    display: grid;
    grid-template-columns: repeat(3, 1fr);
    gap: 12px;
    max-width: 420px;
    margin: 25px auto;
}

button {
    height: 75px;
    border: none;
    border-radius: 12px;
    font-size: 16px;
    font-weight: bold;
    color: white;
    background: #2563eb;
    cursor: pointer;
}

button:active {
    transform: scale(0.96);
}

.stop {
    background: #dc2626;
}

.voice {
    background: #7c3aed;
    width: 80%;
}

.active {
    outline: 4px solid #facc15;
}

.info {
    margin-top: 25px;
    color: #cbd5e1;
    font-size: 14px;
    line-height: 1.7;
}

</style>
</head>


<body>

<div class="container">

<h1>Robot Control Dashboard</h1>


<div class="status">

Robot:
<strong>192.168.137.224:1234</strong>

<br>

Command:
<strong id="command">STOP</strong>

<br>

Status:
<strong id="status">Ready</strong>

</div>


<div class="speed">

Speed

<br>

<input
    id="speed"
    type="range"
    min="60"
    max="255"
    value="180"
>

<div class="speedValue">
<span id="speedValue">180</span>
</div>

</div>


<div class="controls">

<div></div>

<button data-mode="forward">
▲<br>
FORWARD
</button>

<div></div>


<button data-mode="left">
◀<br>
LEFT
</button>


<button class="stop" id="stop">
STOP
</button>


<button data-mode="right">
▶<br>
RIGHT
</button>


<div></div>


<button data-mode="backward">
▼<br>
BACKWARD
</button>

<div></div>

</div>


<button class="voice" id="voice">
START VOICE CONTROL
</button>

<p id="voiceStatus">
Voice control OFF
</p>


<div class="info">

<strong>Keyboard Control</strong><br>

W / ↑ = Forward<br>
S / ↓ = Backward<br>
A / ← = Left<br>
D / → = Right<br>
SPACE = Stop

<br><br>

Movement continues until another command
or STOP is given.

</div>

</div>


<script>

const speedSlider = document.getElementById("speed");

const speedValue = document.getElementById("speedValue");

const commandDisplay = document.getElementById("command");

const statusDisplay = document.getElementById("status");

const voiceButton = document.getElementById("voice");

const voiceStatus = document.getElementById("voiceStatus");

let voiceEnabled = false;

let recognition = null;


// ============================================================
// SPEED SLIDER
// ============================================================

speedSlider.addEventListener("input", function() {

    speedValue.textContent = speedSlider.value;

});


// ============================================================
// SEND COMMAND
// ============================================================

async function sendCommand(mode) {

    const speed = Number(speedSlider.value);

    let command = {
        mode: "normal",
        speed: 0
    };


    if (mode === "forward") {

        command.mode = "normal";
        command.speed = speed;

    }

    else if (mode === "backward") {

        command.mode = "normal";
        command.speed = -speed;

    }

    else if (mode === "left") {

        command.mode = "left";
        command.speed = speed;

    }

    else if (mode === "right") {

        command.mode = "right";
        command.speed = speed;

    }

    else if (mode === "stop") {

        command.mode = "normal";
        command.speed = 0;

    }


    try {

        const response = await fetch(
            "/command",
            {
                method: "POST",

                headers: {
                    "Content-Type": "application/json"
                },

                body: JSON.stringify(command)
            }
        );


        if (!response.ok) {

            throw new Error(
                "HTTP " + response.status
            );

        }


        if (mode === "stop") {

            commandDisplay.textContent = "STOP";

        }

        else {

            commandDisplay.textContent =
                mode.toUpperCase() +
                " " +
                speed;

        }


        statusDisplay.textContent =
            "Command active";


    }

    catch (error) {

        statusDisplay.textContent =
            "Connection error";

        console.error(error);

    }


    document.querySelectorAll("[data-mode]").forEach(
        button => {
            button.classList.remove("active");
        }
    );


    if (mode !== "stop") {

        const selected =
            document.querySelector(
                '[data-mode="' + mode + '"]'
            );

        if (selected) {
            selected.classList.add("active");
        }

    }

}


// ============================================================
// BUTTONS
// ============================================================

document.querySelectorAll("[data-mode]").forEach(
    button => {

        button.addEventListener(
            "click",
            function() {

                sendCommand(
                    button.dataset.mode
                );

            }
        );

    }
);


document.getElementById("stop").addEventListener(
    "click",
    function() {

        sendCommand("stop");

    }
);


// ============================================================
// KEYBOARD
// ============================================================

document.addEventListener(
    "keydown",
    function(event) {

        if (event.repeat) {
            return;
        }


        const key = event.key.toLowerCase();


        if (key === "w" || key === "arrowup") {

            event.preventDefault();

            sendCommand("forward");

        }

        else if (key === "s" || key === "arrowdown") {

            event.preventDefault();

            sendCommand("backward");

        }

        else if (key === "a" || key === "arrowleft") {

            event.preventDefault();

            sendCommand("left");

        }

        else if (key === "d" || key === "arrowright") {

            event.preventDefault();

            sendCommand("right");

        }

        else if (key === " ") {

            event.preventDefault();

            sendCommand("stop");

        }

    }
);


// ============================================================
// VOICE
// ============================================================

const SpeechRecognition =
    window.SpeechRecognition ||
    window.webkitSpeechRecognition;


function processVoice(text) {

    text = text.toLowerCase();


    if (
        text.includes("stop") ||
        text.includes("halt")
    ) {

        sendCommand("stop");

    }

    else if (
        text.includes("forward") ||
        text.includes("go ahead")
    ) {

        sendCommand("forward");

    }

    else if (
        text.includes("backward") ||
        text.includes("reverse") ||
        text.includes("go back")
    ) {

        sendCommand("backward");

    }

    else if (text.includes("left")) {

        sendCommand("left");

    }

    else if (text.includes("right")) {

        sendCommand("right");

    }

}


function startVoice() {

    if (!SpeechRecognition) {

        voiceStatus.textContent =
            "Use Chrome or Edge for voice control.";

        return;

    }


    recognition = new SpeechRecognition();

    recognition.lang = "en-US";

    recognition.continuous = true;

    recognition.interimResults = false;


    recognition.onstart = function() {

        voiceEnabled = true;

        voiceButton.textContent =
            "STOP VOICE CONTROL";

        voiceStatus.textContent =
            "Listening...";

    };


    recognition.onresult = function(event) {

        const result =
            event.results[
                event.results.length - 1
            ];


        if (result.isFinal) {

            const text =
                result[0].transcript;


            voiceStatus.textContent =
                "Heard: " + text;


            processVoice(text);

        }

    };


    recognition.onerror = function(event) {

        console.log(
            "Voice error:",
            event.error
        );

    };


    recognition.onend = function() {

        if (voiceEnabled) {

            setTimeout(
                function() {

                    try {
                        recognition.start();
                    }
                    catch (error) {
                        console.log(error);
                    }

                },
                500
            );

        }

    };


    recognition.start();

}


function stopVoice() {

    voiceEnabled = false;


    if (recognition) {

        recognition.stop();

        recognition = null;

    }


    voiceButton.textContent =
        "START VOICE CONTROL";

    voiceStatus.textContent =
        "Voice control OFF";

}


voiceButton.addEventListener(
    "click",
    function() {

        if (voiceEnabled) {

            stopVoice();

        }

        else {

            startVoice();

        }

    }
);


// Initial STOP

sendCommand("stop");

</script>

</body>
</html>
"""


# ============================================================
# HTTP SERVER
# ============================================================

class DashboardHandler(BaseHTTPRequestHandler):

    def log_message(self, format, *args):
        pass


    def send_text_response(
        self,
        status,
        content_type,
        body
    ):

        body_bytes = body.encode("utf-8")

        self.send_response(status)

        self.send_header(
            "Content-Type",
            content_type
        )

        self.send_header(
            "Content-Length",
            str(len(body_bytes))
        )

        self.send_header(
            "Cache-Control",
            "no-store"
        )

        self.end_headers()

        self.wfile.write(body_bytes)


    def do_GET(self):

        if self.path in ("/", "/index.html"):

            self.send_text_response(
                200,
                "text/html; charset=utf-8",
                HTML
            )

        else:

            self.send_text_response(
                404,
                "text/plain; charset=utf-8",
                "Not Found"
            )


    def do_POST(self):

        global current_command


        if self.path != "/command":

            self.send_text_response(
                404,
                "application/json",
                '{"error":"Not Found"}'
            )

            return


        try:

            content_length = int(
                self.headers.get(
                    "Content-Length",
                    "0"
                )
            )


            if content_length <= 0:

                raise ValueError(
                    "Empty request"
                )


            body = self.rfile.read(
                content_length
            )


            data = json.loads(
                body.decode("utf-8")
            )


            mode = str(
                data.get(
                    "mode",
                    "normal"
                )
            ).lower()


            speed = int(
                data.get(
                    "speed",
                    0
                )
            )


            if mode not in (
                "normal",
                "left",
                "right"
            ):

                raise ValueError(
                    "Invalid mode"
                )


            speed = max(
                -255,
                min(
                    255,
                    speed
                )
            )


            if mode in ("left", "right"):

                speed = abs(speed)


            if speed == 0:

                mode = "normal"


            new_command = (
                f"{mode}:{speed}"
            )


            with command_lock:

                current_command = new_command


            print(
                "New command:",
                new_command
            )


            response = json.dumps(
                {
                    "ok": True,
                    "command": new_command
                }
            )


            self.send_text_response(
                200,
                "application/json; charset=utf-8",
                response
            )


        except Exception as error:

            response = json.dumps(
                {
                    "ok": False,
                    "error": str(error)
                }
            )


            self.send_text_response(
                400,
                "application/json; charset=utf-8",
                response
            )


# ============================================================
# CONTINUOUS UDP LOOP
# ============================================================

def velocity_loop():

    last_command = None


    while True:

        with command_lock:

            command = current_command


        try:

            udp_socket.sendto(
                command.encode("utf-8"),
                (
                    ROBOT_IP,
                    ROBOT_PORT
                )
            )


            if command != last_command:

                print(
                    "UDP active:",
                    command
                )

                last_command = command


        except Exception as error:

            print(
                "UDP error:",
                error
            )


        time.sleep(
            SEND_INTERVAL
        )


# ============================================================
# MAIN
# ============================================================

def main():

    sender_thread = threading.Thread(
        target=velocity_loop,
        daemon=True
    )

    sender_thread.start()


    server = ThreadingHTTPServer(
        (HOST, PORT),
        DashboardHandler
    )


    print("=" * 60)

    print(
        "ROBOT CONTROL DASHBOARD"
    )

    print("=" * 60)

    print(
        "Dashboard: http://localhost:8000"
    )

    print(
        "Robot IP:",
        ROBOT_IP
    )

    print(
        "Robot UDP port:",
        ROBOT_PORT
    )

    print(
        "Velocity loop: every",
        SEND_INTERVAL,
        "seconds"
    )

    print(
        "Press Ctrl+C to stop."
    )

    print("=" * 60)


    try:

        server.serve_forever()


    except KeyboardInterrupt:

        print(
            "\nStopping dashboard..."
        )


    finally:

        with command_lock:

            current_command = "normal:0"


        try:

            udp_socket.sendto(
                b"normal:0",
                (
                    ROBOT_IP,
                    ROBOT_PORT
                )
            )

        except Exception:
            pass


        server.server_close()

        udp_socket.close()


        print(
            "Dashboard stopped."
        )


# ============================================================
# START PROGRAM
# ============================================================

if __name__ == "__main__":

    main()