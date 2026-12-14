/* FM-1 Felucca OTA protocol over Web MIDI. */
(function () {
    const HS_QUERY = new Uint8Array([0xF0, 0x00, 0x32, 0x45, 0x00, 0x00, 0x00, 0x40, 0x7F, 0xF7]);
    const UPGRADE = new Uint8Array([0xF0, 0x22, 0x24, 0x35, 0x7F, 0xF7]);
    const FINISH_CHECK = 0xE0000000;
    const FINISH_WRITE = 0xF0000000;
    const MAX_DATA = 512;
    const BLOCK_SIZE = 0x30;
    const BLOCK_DATA = 0x2F;
    const IDENTITY_BLOCKS = 20;

    function pack7(data) {
        const out = [];
        let acc = 0;
        let bits = 0;
        for (const byte of data) {
            acc |= byte << bits;
            bits += 8;
            while (bits >= 7) {
                out.push(acc & 0x7F);
                acc >>= 7;
                bits -= 7;
            }
        }
        if (bits) out.push(acc & 0x7F);
        return out;
    }

    function unpack7(data) {
        const out = [];
        let acc = 0;
        let bits = 0;
        for (const byte of data) {
            acc |= (byte & 0x7F) << bits;
            bits += 7;
            if (bits >= 8) {
                out.push(acc & 0xFF);
                acc >>= 8;
                bits -= 8;
            }
        }
        return out;
    }

    function read32(data, offset) {
        return (data[offset] | (data[offset + 1] << 8) |
            (data[offset + 2] << 16) | (data[offset + 3] << 24)) >>> 0;
    }

    function read24(data, offset) {
        return data[offset] | (data[offset + 1] << 8) | (data[offset + 2] << 16);
    }

    function response(address, data, flags = 0) {
        const length = data.length;
        const body = [0x00, 0x59, 0x30, (length + 8) & 0xFF,
            (length + 8) >> 8, 0, flags];
        body.push(address & 0xFF, (address >>> 8) & 0xFF,
            (address >>> 16) & 0xFF, (address >>> 24) & 0xFF,
            length & 0xFF, length >> 8, 0, ...data);
        let checksum = 0;
        for (let i = 6; i < body.length; i++) checksum += body[i];
        body.push((~checksum) & 0xFF);
        return new Uint8Array([0xF0, ...pack7(body), 0xF7]);
    }

    function parseRequest(message) {
        if (message.length < 2 || message[0] !== 0xF0 ||
            message[message.length - 1] !== 0xF7) return null;
        const data = unpack7(message.slice(1, -1));
        if (data.length !== 15 || data[0] !== 0 || data[1] !== 0x59 ||
            data[2] !== 0x30 || ((~data.slice(6, 14).reduce((a, b) => a + b, 0)) & 0xFF) !== data[14]) {
            return null;
        }
        return { flags: data[6], address: read32(data, 7), length: read24(data, 11) };
    }

    function parseIdentity(message) {
        if (message.length < 2 || message[0] !== 0xF0 ||
            message[message.length - 1] !== 0xF7) return null;
        const data = unpack7(message.slice(1, -1));
        if (data.length !== 34 || data[0] !== 0 || data[1] !== 0x59 || data[2] !== 0x11) return null;
        const end = data.slice(6, 33).indexOf(0);
        const bytes = data.slice(6, end < 0 ? 33 : 6 + end);
        return new TextDecoder('latin1').decode(new Uint8Array(bytes));
    }

    function logicalImage(raw) {
        const image = [];
        for (let i = 0; i < IDENTITY_BLOCKS; i++) {
            image.push(...raw.slice(i * BLOCK_SIZE, i * BLOCK_SIZE + BLOCK_DATA));
        }
        image.push(...raw.slice(IDENTITY_BLOCKS * BLOCK_SIZE));
        return new Uint8Array(image);
    }

    class MidiQueue {
        constructor(input) {
            this.input = input;
            this.queue = [];
            this.waiters = [];
            this.previous = input.onmidimessage;
            input.onmidimessage = event => {
                const message = new Uint8Array(event.data);
                const waiter = this.waiters.shift();
                if (waiter) waiter(message);
                else this.queue.push(message);
            };
        }

        next(timeout) {
            if (this.queue.length) return Promise.resolve(this.queue.shift());
            return new Promise((resolve, reject) => {
                const timer = setTimeout(() => reject(new Error('Timed out waiting for the FM-1')), timeout);
                this.waiters.push(message => {
                    clearTimeout(timer);
                    resolve(message);
                });
            });
        }

        close() {
            this.input.onmidimessage = this.previous;
        }
    }

    function send(output, message) {
        output.send(message);
    }

    async function handshake(port) {
        const queue = new MidiQueue(port.input);
        try {
            for (let attempt = 0; attempt < 3; attempt++) {
                send(port.output, HS_QUERY);
                try {
                    const identity = parseIdentity(await queue.next(2000));
                    if (identity) return identity;
                } catch (_) {
                    // Retry the handshake; the FM-1 can drop the first packet after opening.
                }
            }
            return null;
        } finally {
            queue.close();
        }
    }

    async function serve(port, image, finishAddress, progress) {
        const queue = new MidiQueue(port.input);
        let served = 0;
        try {
            while (true) {
                const request = parseRequest(await queue.next(8000));
                if (!request) continue;
                if (request.address === FINISH_CHECK || request.address === FINISH_WRITE) {
                    send(port.output, response(request.address, new TextEncoder().encode('success\0')));
                    if (request.address === finishAddress) return;
                    continue;
                }
                if (request.length > MAX_DATA || request.address + request.length > image.length) {
                    throw new Error('FM-1 requested data outside the firmware package');
                }
                send(port.output, response(request.address,
                    image.slice(request.address, request.address + request.length), request.flags));
                served++;
                progress(served, request.address + request.length);
            }
        } finally {
            queue.close();
        }
    }

    async function sendFirmwareUpdate(port, rawData) {
        if (!port || !port.output || !port.input) {
            throw new Error('Select a MIDI device with both input and output ports');
        }
        if (typeof port.output.send !== 'function') {
            throw new Error('Selected MIDI device cannot send firmware data');
        }
        if (window.testMode) {
            updateStatus('info', 'Test mode: firmware transfer simulated.');
            await sleep(500);
            updateStatus('success', 'Test mode: firmware simulation completed successfully.');
            return;
        }

        const image = logicalImage(rawData);
        const progress = (count, address) => {
            const percent = Math.min(99, Math.round((address / image.length) * 100));
            document.getElementById('progressFill').style.width = `${percent}%`;
            if (count % 10 === 0) updateStatus('info', `Sending firmware... ${percent}% complete`);
        };

        updateStatus('info', 'Checking firmware package with the FM-1...');
        if (!await handshake(port)) throw new Error('FM-1 did not answer the MIDI handshake');
        send(port.output, UPGRADE);
        await sleep(2000);
        await serve(port, image, FINISH_CHECK, progress);

        updateStatus('info', 'Switching FM-1 to update mode...');
        await sleep(3000);
        if (!await handshake(port)) throw new Error('FM-1 update loader did not appear');
        send(port.output, UPGRADE);
        await sleep(2000);
        await serve(port, image, FINISH_WRITE, progress);

        updateStatus('info', 'Restarting FM-1...');
        await sleep(3000);
        if (!await handshake(port)) throw new Error('FM-1 did not return after the update');
        document.getElementById('progressFill').style.width = '100%';
        updateStatus('success', 'Firmware uploaded successfully. The FM-1 will now reboot.');
    }

    window.sendFirmwareUpdate = sendFirmwareUpdate;
})();
