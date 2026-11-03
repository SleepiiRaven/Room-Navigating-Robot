// Run with CCS scripting/run.sh, which provides initScripting().
const { join, resolve } = require('node:path');
const project = resolve(__dirname, '..');
let ds;
let session;
try {
    ds = initScripting({ timeout: 30000 });
    ds.configure(join(project, 'targetConfigs/Tiva TM4C123GH6PM.ccxml'));
    session = ds.openSession(/CORTEX_M4_0/i);
    console.log('Connecting to the Tiva board…');
    session.target.connect();
    if (process.argv[3] === 'check') {
        console.log('Board connection succeeded. No firmware uploaded.');
    } else {
        console.log('Uploading the program…');
        session.memory.loadProgram(join(project, 'Debug/comp462final.out'));
        session.target.run(false);
        console.log('Program started on the Tiva board.');
    }
} catch (error) {
    console.error(`\nTiva connection/upload failed: ${error.message || error}`);
    console.error('Connect the DEBUG USB port with a data cable, set board power to DEBUG, and close any CCS debug session before retrying.');
    process.exitCode = 1;
} finally {
    try {
        if (session && session.target.isConnected()) session.target.disconnect();
    } catch (error) {
        console.error(`Disconnect failed: ${error.message || error}`);
        process.exitCode = 1;
    }
    if (ds) ds.shutdown();
}
// The TI launcher otherwise exits with 0 after importing the script.
if (process.exitCode) process.exit(process.exitCode);
