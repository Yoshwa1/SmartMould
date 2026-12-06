'use strict';

let configSupported = false, confirmedConfig = '', configBusy = false, configTimer;
let configMessage = '', supportsFastMotion = false;
let deviceModel = '';
const deviceNotes = {
    Original: 'Removable microSD. The mould temperature probe is read once per second.',
    Compact: 'Removable microSD. The housing button controls recording.',
    Mini: '512 MB built-in storage. Tap the housing button to record or stop. Hold it for power.'
};
const configIds = ['cfgMotion','cfgAir','buttonMode','cfgDuration'];
function configValues() { return configIds.map(id=>el(id).value).join(' '); }

function resetConfig() {
    deviceModel = '';
    el('configForm').reset();
    clearTimeout(configTimer);
    configSupported = configBusy = supportsFastMotion = false;
    confirmedConfig = configMessage = '';
}

// Each stream starts at elapsed_ms=0. Add one byte per timestamp digit,
// counting the samples beyond 10 ms, 100 ms, 1000 ms, etc.
function estimatedStreamBytes(count, rate, rowAfterTime) {
    let bytes=count*(1+rowAfterTime.length);
    for (let boundary=10; Math.ceil(boundary*rate/1000)<count; boundary*=10) {
        bytes+=count-Math.ceil(boundary*rate/1000);
    }
    return bytes;
}

function syncConfigControls() {
    el('settingsTitle').textContent = deviceModel ? deviceModel+' settings' : 'Device settings';
    el('settingsSummary').textContent = !writer ? 'Connect a logger to see its settings.' :
        deviceNotes[deviceModel] || (configSupported ? 'Settings reported by the connected logger.' :
        'Waiting for settings support. Older firmware may only offer controls on the Viewer tab.');
    el('configForm').hidden = !writer || !configSupported;
    const fastAvailable = supportsFastMotion;
    for (const option of el('cfgMotion').options) {
        if (Number(option.value)>=250) option.hidden=option.disabled=!fastAvailable;
    }
    el('motionRange').textContent=fastAvailable?'1–500 Hz':'1–20 Hz';
    const timed = el('buttonMode').value === '1';
    for (const id of configIds) el(id).disabled = !confirmedConfig || recording || configBusy;
    el('cfgDuration').disabled ||= !timed;
    el('planLabel').hidden = timed;
    el('planMinutes').disabled = timed;
    el('buttonHint').textContent = timed
        ? 'Press once to start. The logger stops at the set duration. Press again to finish early.'
        : 'Press once to start recording. Press again to stop.';
    el('saveConfig').disabled = !confirmedConfig || configBusy || recording || configValues()===confirmedConfig;
    el('configStatus').textContent = !writer ? 'Connect a logger to save settings.' :
        recording ? 'Stop the recording to change settings.' :
        configMessage || (!configSupported ? 'Persistent settings require the updated logger firmware.' :
        configValues()===confirmedConfig ? 'Settings match the logger.' : 'Changes have not been saved.');
    const seconds = timed ? el('cfgDuration').valueAsNumber : 60*el('planMinutes').valueAsNumber;
    const motion = Math.ceil(seconds*Number(el('cfgMotion').value));
    const air = Math.ceil(seconds*Number(el('cfgAir').value));
    const header='elapsed_ms,x_g,y_g,z_g,total_g,mould_C,air_C,rh_pct,sensor\n';
    const bytes=header.length
        + estimatedStreamBytes(motion,Number(el('cfgMotion').value),',-0.123,0.456,1.000,1.109,,,,motion\n')
        + estimatedStreamBytes(air,Number(el('cfgAir').value),',,,,,,22.00,50.00,air\n');
    el('storageEstimate').textContent = seconds>0 && Number.isFinite(bytes)
        ? '≈ '+(bytes>=1048576?(bytes/1048576).toFixed(2)+' MiB':(bytes/1024).toFixed(1)+' KiB')+
          ' · '+motion.toLocaleString()+' motion samples · '+air.toLocaleString()+' air samples'
        : 'Enter a duration to estimate file size.';
}

function requestConfig(command) {
    clearTimeout(configTimer);
    configBusy=true;
    configMessage=command==='CONFIG'?'Reading logger settings…':'Saving to logger…';
    syncConfigControls();
    configTimer=setTimeout(()=>{
        configBusy=false;
        configMessage='No confirmation from logger. Check the connection.';
        syncConfigControls();
    },5000);
    sendCommand(command);
}

function processConfig(line) {
    const model = /^MODEL (Original|Compact|Mini)$/.exec(line);
    if (model) {
        deviceModel=model[1];
        syncConfigControls();
        return true;
    }
    if (line==='CAP FAST_MOTION') {
        supportsFastMotion=true;
        syncConfigControls();
        return true;
    }
    if (line==='CAP CONFIG1') {
        configSupported=true;
        if (!confirmedConfig && !configBusy) requestConfig('CONFIG');
        el('options').hidden=true;
        return true;
    }
    const match=/^CFG (\d+) (\d+) ([01]) (\d+)$/.exec(line);
    if (!match && !line.startsWith('CFGERR ')) return false;
    clearTimeout(configTimer);
    configBusy=false;
    if (match) {
        configIds.forEach((id,i)=>el(id).value=match[i+1]);
        confirmedConfig=configValues();
        configMessage='Settings match the logger.';
    } else configMessage=line.slice(7);
    syncConfigControls();
    return true;
}

el('configForm').oninput=()=>{configMessage='';syncConfigControls()};
el('configForm').onsubmit=e=>{
    e.preventDefault();
    if (el('saveConfig').disabled) return;
    if (el('cfgDuration').disabled) el('cfgDuration').value=confirmedConfig.split(' ')[3];
    requestConfig('CONFIG '+configValues());
};

function switchPage() {
    const page=location.hash==='#settings'?'settings':location.hash==='#compare'?'compare':'viewer';
    for (const name of ['viewer','settings','compare']) {
        el(name+'Page').hidden=page!==name;
        el(name+'Tab').setAttribute('aria-current',page===name?'page':'false');
    }
    if (page==='compare') openComparison();
    if (page==='viewer') redraw();
}
window.addEventListener('hashchange',switchPage);
switchPage();
syncConfigControls();
