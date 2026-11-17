// VS Code's built-in JavaScript launcher runs this wrapper; the firmware runs on the Tiva.
const { spawnSync } = require('node:child_process');
const { join, resolve } = require('node:path');
const { appendFileSync, existsSync, readdirSync } = require('node:fs');

const project = resolve(__dirname, '..');
const ccs = '/Applications/ti/ccs2101/ccs';
const mode = process.argv[2] || 'run';
if (!['build', 'run', 'check', 'serial'].includes(mode)) {
    console.error('Usage: node tools/run.cjs [build|run|check|serial]');
    process.exit(1);
}
// Do not propagate VS Code's JavaScript debugger into TI's debugger process.
const env = { ...process.env };
delete env.NODE_OPTIONS;
delete env.VSCODE_INSPECTOR_OPTIONS;
delete env.ELECTRON_RUN_AS_NODE;

function execute(command, args, cwd) {
    const result = spawnSync(command, args, { cwd, env, stdio: 'inherit' });
    if (result.error) console.error(result.error.message);
    if (result.error || result.status !== 0) process.exit(result.status || 1);
}

function openSerial() {
    const ports = readdirSync('/dev').filter(name => name.startsWith('cu.usbmodem')).sort();
    const port = env.TIVA_SERIAL_PORT || (ports.length === 1 ? join('/dev', ports[0]) : undefined);
    if (!port) {
        console.error(ports.length
            ? `Multiple USB serial ports found: ${ports.join(', ')}. Set TIVA_SERIAL_PORT to the board's /dev/cu.usbmodem… path.`
            : 'No Tiva serial port found. Connect the board through its DEBUG USB port, then try again.');
        process.exit(1);
    }
    if (!existsSync(port)) {
        console.error(`Serial port does not exist: ${port}`);
        process.exit(1);
    }
    if (!process.stdin.isTTY || !process.stdout.isTTY) {
        console.error('Serial output needs an interactive terminal. Use the Run Code button in VS Code.');
        process.exit(1);
    }
    // Match ConfigureUART(115200, ...) in main.c. Override if that baud rate changes.
    const baud = env.TIVA_SERIAL_BAUD || '115200';
    if (!/^\d+$/.test(baud) || Number(baud) <= 0) {
        console.error('TIVA_SERIAL_BAUD must be a positive baud rate, such as 115200.');
        process.exit(1);
    }
    const logPath = join(project, 'log.txt');
    appendFileSync(logPath, `\n===== Serial session ${new Date().toISOString()} | ${port} | ${baud} baud =====\n`);
    console.log(`Opening serial output: ${port} at ${baud} baud.`);
    console.log(`Saving serial output to ${logPath} (appending; previous runs are kept).`);
    console.log('Before running again, exit screen: Ctrl+A, then K, then Y.');
    console.log('Press RESET on the board after screen opens to see startup messages again.');
    execute('/usr/bin/screen', ['-c', join(__dirname, 'serial.screenrc'), '-L', '-S', 'tiva-serial', port, baud], project);
}

if (mode !== 'serial' && !existsSync(join(ccs, 'utils/bin/gmake'))) {
    console.error(`CCS was not found at ${ccs}. Update the path in tools/run.cjs.`);
    process.exit(1);
}
if (mode === 'build' || mode === 'run') {
    console.log('Building the Tiva program…');
    // Rebuild all sources so edits to headers are included even without CCS's
    // post-processing of generated .d_raw dependency files. Target the output
    // directly to avoid the generated makefile's recursive "all" build.
    execute(join(ccs, 'utils/bin/gmake'), ['-B', '-j4', 'comp462final.out'], join(project, 'Debug'));
    console.log('Build succeeded: Debug/comp462final.out');
}
if (mode === 'run' || mode === 'check') {
    execute('/bin/sh', [join(ccs, 'scripting/run.sh'), join(__dirname, 'board.cjs'), mode], project);
}
if (mode === 'run' || mode === 'serial') openSerial();
