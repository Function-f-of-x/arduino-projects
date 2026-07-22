#ifndef INDEX_H
#define INDEX_H

const char* mainPage PROGMEM = R"htmldata(
<!DOCTYPE html>
<html lang="ru">

<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>STM32 LED</title>
  <style>
    * {
      margin: 0;
      padding: 0;
      box-sizing: border-box;
    }

    body {
      font-family: 'Segoe UI', Tahoma, sans-serif;
      background: #0f172a;
      color: #eee;
      display: flex;
      justify-content: center;
      align-items: center;
      min-height: 100vh;
    }

    .container {
      text-align: center;
      background: #1e293b;
      padding: 40px;
      box-shadow: 6px 6px #00000080;
    }

    .btn-shadow {
      box-shadow: 6px 6px #00000080;
      border-radius: 50%;
    }

    #led-btn {
      width: 200px;
      height: 200px;
      border-radius: 50%;
      border: none;
      font-size: 24px;
      font-weight: bold;
      cursor: pointer;
      transition: all 0.2s ease;
      background: #ff0000;
      color: white;
    }

    #led-btn.on {
      background: #00ff00;
    }

    #led-btn:active {
      transform: translate(4px, 4px);
    }

    #status {
      position: absolute;
      bottom: 3px;
      right: 8px;
      font-size: 18px;
      color: #2e405c;
      text-align: right;
    }
  </style>
</head>

<body>
  <div class="container">
    <div class="btn-shadow">
      <button id="led-btn" onclick="toggleLED()">OFF</button>
    </div>
  </div>
  <p id="status">Загрузка...</p>
  <script>
    const webSocket = new WebSocket('ws://' + window.location.hostname + ':81');

    let isLedOn = false;
    let status = document.getElementById('status');
    let button = document.getElementById('led-btn');
    let wsConnected = false;

    webSocket.onopen = () => {
      wsConnected = true;
      updateStatus();
    }

    webSocket.onclose = () => {
      wsConnected = false;
    }

    webSocket.onmessage = (event) => {
      const data = JSON.parse(event.data);
      let command = data.serverCommand;
      if (command == "toggle") {
        let state = data.state;
        isLedOn = state == 1 ? true : false;
        button.classList.toggle('on', isLedOn);
        button.textContent = isLedOn ? "ON" : "OFF";
        status.textContent = "Кнопка обновлена!";
        updateStatus();
      } else if (command == "renponseStatus") {
        status.textContent = wsConnected ? (data.stmConnected ? "Всё подключено!" : "STM отключён") : "Ошибка связи с ESP";
      }
    }

    function toggleLED() {
      if (wsConnected) {
        isLedOn = !isLedOn;
        button.classList.toggle('on', isLedOn);
        button.textContent = isLedOn ? "ON" : "OFF";
        webSocket.send(JSON.stringify({ clientCommand: "toggle", state: Number(isLedOn) }))
        status.textContent = "Команда отправлена"
      }
      updateStatus();
    }

    async function updateStatus() {
      await new Promise(resolve => setTimeout(resolve, 2000));
      webSocket.send(JSON.stringify({ clientCommand: "reqestStatus" }))
    }

  </script>
</body>

</html>
)htmldata";
#endif