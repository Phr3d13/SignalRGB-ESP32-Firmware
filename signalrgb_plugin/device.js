// SignalRGB ESP32 LED Controller Plugin
// This is a minimal example for UDP communication

const dgram = require('dgram');

module.exports = class ESP32LEDController {
    constructor(config) {
        this.ip = config.ip;
        this.port = config.port || 7777;
        this.ledCount = config.led_count || 30;
        this.socket = dgram.createSocket('udp4');
    }

    sendFrame(frameData) {
        // frameData should be a Buffer containing RGB values for all LEDs
        this.socket.send(frameData, 0, frameData.length, this.port, this.ip, (err) => {
            if (err) console.error('UDP send error:', err);
        });
    }

    close() {
        this.socket.close();
    }
};
