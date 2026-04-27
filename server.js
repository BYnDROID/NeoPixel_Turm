const express = require('express');
const mqtt = require('mqtt');
const path = require('path');
const app = express();
const port = 3077;

app.use(express.json());
app.use(express.static(__dirname));

const mqttClient = mqtt.connect('mqtt://192.168.0.26', {
    username: 'xxxxxx', password: 'xxxxxx',
    clientId: 'LED_SERVER_ROBUST_' + Math.random().toString(16).substring(2, 8)
});

mqttClient.on('connect', () => console.log('✅ Verbunden mit 192.168.0.26'));

app.get('/', (req, res) => {
    res.sendFile(path.join(__dirname, 'index.html'));
});

app.post('/api/control', (req, res) => {
    console.log('📤 Befehl:', req.body);
    mqttClient.publish('LED_TURM/control', JSON.stringify(req.body));
    res.sendStatus(200);
});

app.listen(port, () => console.log(`🚀 http://localhost:${port}`));