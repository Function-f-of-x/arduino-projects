#ifndef INDEX_H
#define INDEX_H

const char* mainPage PROGMEM = R"htmldata(
<!DOCTYPE html>
<html lang="ru">

<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Title</title>
  <style>
  </style>
</head>

<body>
  <script>
    const webSocket = new WebSocket('ws://' + window.location.hostname + ':81');

    let wsConnected = false;

    webSocket.onopen = () => {
      wsConnected = true;
    }

    webSocket.onclose = () => {
      wsConnected = false;
    }

    webSocket.onmessage = (event) => {
      const data = JSON.parse(event.data);
    }

  </script>
</body>

</html>

)htmldata";
#endif