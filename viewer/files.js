'use strict';

const sourcePicker = document.getElementById('source');
const filePicker = document.getElementById('files');
const fileStatus = document.getElementById('fileStatus');
const recordings = [];
let selectionVersion = 0;
let displayedSource = 'live';

function parseRecording(text) {
    const lines = text.trim().split(/\r?\n/);
    const header = lines[0].split(',').map(name => name.trim());
    const channels = ['elapsed_ms','x_g','y_g','z_g','total_g','mould_C','air_C','rh_pct'];
    const indices = channels.map(name => header.indexOf(name));
    if (indices.slice(0,4).includes(-1)) {
        throw Error('Expected a SmartMould CSV with elapsed_ms, x_g, y_g and z_g columns.');
    }
    const sensorIndex = header.indexOf('sensor');
    const rows = [];
    for (let i = 1; i < lines.length; i++) {
        if (!lines[i].trim()) continue;
        const cells = lines[i].split(',');
        const row = indices.map(index => {
            const value = cells[index]?.trim();
            return value ? Number(value) : NaN;
        });
        if (cells.length !== header.length || !Number.isFinite(row[0]) ||
            row[0] < 0 || (rows.length && row[0] < rows.at(-1)[0])) {
            throw Error('Invalid recording row or elapsed time at line '+(i+1)+'.');
        }
        if (sensorIndex >= 0) row.push(cells[sensorIndex].trim());
        rows.push(row);
    }
    if (!rows.length) throw Error('This recording contains no samples.');
    return rows;
}

async function recordingRows(source) {
    const samplePath=[...sourcePicker.options].find(option=>option.value===source)?.dataset.csv;
    if (samplePath) {
        const response=await fetch(samplePath);
        if (!response.ok) throw Error('Could not load the sample recording.');
        return parseRecording(await response.text());
    }
    return parseRecording(await recordings[Number(source)].text());
}

async function viewSource() {
    const version = ++selectionVersion;
    const source = sourcePicker.value;
    if (source === 'live') {
        document.getElementById('sampleDownload').hidden=true;
        displayedSource = source;
        fileStatus.textContent = '';
        displayRows(null);
        return;
    }
    const option = sourcePicker.selectedOptions[0];
    fileStatus.textContent = 'Opening '+option.textContent+'…';
    try {
        const rows=await recordingRows(source);
        if (version !== selectionVersion) return;
        const link=document.getElementById('sampleDownload');
        link.hidden=!option.dataset.csv;
        if (option.dataset.csv) link.href=option.dataset.csv;
        displayRows(rows);
        displayedSource = source;
        fileStatus.textContent = '';
    } catch (err) {
        if (version !== selectionVersion) return;
        sourcePicker.value = displayedSource;
        fileStatus.textContent = option.textContent+' — '+err.message;
    }
}

function addRecordings(files, showFirst = true) {
    const first = recordings.length;
    for (const file of files) {
        sourcePicker.add(new Option(file.name, String(recordings.length)));
        recordings.push(file);
    }
    document.dispatchEvent(new Event('recordingschanged'));
    if (recordings.length > first && showFirst) {
        sourcePicker.value = String(first);
        void viewSource();
    }
}

document.getElementById('openFiles').onclick = () => filePicker.click();
filePicker.onchange = () => {
    addRecordings(filePicker.files);
    filePicker.value = '';
};
sourcePicker.onchange = viewSource;
