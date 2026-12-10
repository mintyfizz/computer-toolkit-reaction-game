const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const net = require('node:net');
const { spawn } = require('node:child_process');

const project = path.join(__dirname, 'node-red');
const port = Number(process.env.REACTION_PORT || 1881);
const url = 'http://127.0.0.1:' + port + '/dashboard/reaction';
const usbPattern = /^cu\.(usbmodem|usbserial|wchusbserial|SLAB_USBtoUART)/i;
const listUsb = () => fs.readdirSync('/dev').filter(n => usbPattern.test(n)).map(n => '/dev/' + n);

async function start() {
    if (!Number.isInteger(port) || port < 1 || port > 65535) throw new Error('Invalid REACTION_PORT.');
    await new Promise((resolve, reject) => {
        const probe = net.createServer();
        probe.once('error', () => reject(new Error('Port ' + port + ' is in use. Close the other scoreboard or choose another REACTION_PORT.')));
        probe.listen(port, '127.0.0.1', () => probe.close(resolve));
    });
    const temp = fs.mkdtempSync(path.join(os.tmpdir(), 'reaction-uno-'));
    const link = path.join(temp, 'uno');
    let previous = new Set(listUsb());
    let bound = '';
    function scanUsb() {
        const current = new Set(listUsb());
        const added = [...current].filter(p => !previous.has(p));
        previous = current;
        if (bound && !current.has(bound)) {
            bound = '';
            fs.rmSync(link, {force:true});
        }
        if (bound || !added.length) return;
        if (added.length > 1) {
            console.log('Multiple USB ports appeared. Restart with UNO_PORT set to your board: ' + added.join(', '));
            return;
        }
        fs.symlinkSync(added[0], link);
        bound = added[0];
        console.log('Selected Uno port ' + bound);
    }
    if (!process.env.UNO_PORT) console.log('Plug in the Uno when ready. If already plugged in, unplug it and reconnect it.');
    const watcher = process.env.UNO_PORT ? null : setInterval(scanUsb, 500);
    const child = spawn(process.execPath, [
        path.join(project, 'node_modules/node-red/red.js'), '--userDir', project,
        '--settings', path.join(project,'settings.cjs'), '--port', String(port)
    ], {cwd:project, stdio:'inherit', env:{...process.env, UNO_PORT:process.env.UNO_PORT || link}});
    const stop = () => { if (!child.killed) child.kill('SIGTERM'); };
    process.on('SIGINT', stop);
    process.on('SIGTERM', stop);
    let opening = false;
    const ready = setInterval(async () => {
        if (opening) return;
        opening = true;
        try {
            const response = await fetch(url);
            if (!response.ok) return;
            clearInterval(ready);
            console.log('\nDashboard: ' + url + '\nEditor: http://127.0.0.1:' + port + '/\nPress Control-C to stop.');
            if (process.platform === 'darwin') spawn('open', [url], {stdio:'ignore'}).unref();
        } catch { /* Node-RED is still loading its flows. */ }
        finally { opening = false; }
    }, 750);
    child.once('exit', (code) => {
        clearInterval(ready); if (watcher) clearInterval(watcher);
        fs.rmSync(temp,{recursive:true,force:true});
        process.exitCode = code || 0;
    });
}
start().catch(e => { console.error(e.message); process.exitCode=1; });
