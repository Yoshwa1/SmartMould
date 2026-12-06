'use strict';

const chartElement = id => document.getElementById(id);
let liveRows = [], liveOrigin = 0, savedRows = [];
let viewingSaved = false, windowMs = Infinity, position = 1000, drawPending = false;

// Match the native scrollbar thumb to the visible fraction of the recording.
function timeScrollbar(id,onPan) {
    const bar=chartElement(id);
    let synced=0;
    bar.onscroll=()=>{
        const travel=bar.scrollWidth-bar.clientWidth;
        if (bar.hidden || !travel || bar.scrollLeft===synced) return;
        synced=bar.scrollLeft;
        onPan(synced/travel);
    };
    return (duration,span,fraction)=>{
        bar.hidden=!(span>0 && duration-span>0.000001);
        if (bar.hidden) return;
        const width=Math.min(8000000,Math.max(bar.clientWidth+1,Math.round(bar.clientWidth*duration/span)));
        bar.firstElementChild.style.width=width+'px';
        bar.scrollLeft=Math.round((bar.scrollWidth-bar.clientWidth)*fraction);
        synced=bar.scrollLeft;
    };
}

const syncViewerScroll=timeScrollbar('viewerScroll',fraction=>{position=1000*fraction;redraw()});

function redraw() {
    if (drawPending) return;
    drawPending = true;
    requestAnimationFrame(() => { drawPending = false; drawCharts(); });
}

function fitCharts() {
    windowMs = Infinity;
    position = viewingSaved ? 500 : 1000;
    redraw();
}

function resetLive() {
    liveRows = [];
    liveOrigin = performance.now();
    if (!viewingSaved) fitCharts();
}

function appendLive(x, y, z, air, mould, rh) {
    appendLiveRow([x,y,z,Math.hypot(x,y,z),mould,air,rh,Number.isFinite(air)?'':'motion']);
}

function appendLiveRow(values) {
    const elapsed = performance.now() - liveOrigin;
    liveRows.push([elapsed,...values]);
    while (liveRows.length && elapsed - liveRows[0][0] > 60000) liveRows.shift();
    if (!viewingSaved) redraw();
}

function displayRows(rows) {
    viewingSaved = rows !== null;
    savedRows = rows || [];
    savedHasMould = savedRows.some(row => Number.isFinite(row[5]));
    fitCharts();
}

function firstAt(rows, time) {
    let lo = 0, hi = rows.length;
    while (lo < hi) {
        const mid = Math.floor((lo + hi) / 2);
        if (rows[mid][0] < time) lo = mid + 1;
        else hi = mid;
    }
    return lo;
}

function bounds() {
    const rows = viewingSaved ? savedRows : liveRows;
    const first = viewingSaved ? 0 : (rows[0]?.[0] || 0);
    const duration = (rows.at(-1)?.[0] || first) - first;
    const span = Math.min(duration, windowMs);
    const start = first + (duration - span) * position / 1000;
    return {rows, first, start, end:start + span, span, duration};
}

const traceNames=['','X','Y','Z','Total','Mould','Air','RH'];
const traceUnits=['','g','g','g','g','°C','°C','%'];
function paint(id, channels, view, from, until) {
    chartElement(id).classList.toggle('canPan',view.span>0 && view.span<view.duration);
    const traces=channels.map(([col,color])=>({
        rows:view.rows, from, until, color, name:traceNames[col], unit:traceUnits[col],
        right:id==='tempChart' && col===7,
        accepts:row=>col<=4?row[8]!=='air':row[8]!=='motion',
        value:row=>row[col]
    }));
    const axis=id==='extraChart'?'extra'+channels[0][0]:id;
    plotTraces(chartElement(id),view.start,view.end,traces,axisLimits[axis],axisLimits.extra7);
}

function drawCharts() {
    if (chartElement('viewerPage').hidden) return;
    const view=bounds();
    const from=firstAt(view.rows,view.start), until=firstAt(view.rows,view.end+0.000001);
    if (chartElement('rangePanel').open) {
        const table=chartElement('rangeValues');
        const names=['X (g)','Y (g)','Z (g)','Total (g)','Mould (°C)','Air (°C)','Humidity (%)'];
        const entries=names.map((name,index)=>{
            let min=Infinity,max=-Infinity;
            for(let i=from;i<until;i++) {
                const value=view.rows[i][index+1];
                if(Number.isFinite(value)){min=Math.min(min,value);max=Math.max(max,value)}
            }
            const row=document.createElement('tr');
            for(const value of [name,min,max]) {
                row.insertCell().textContent=typeof value==='string'?value:Number.isFinite(value)?String(value):'—';
            }
            return row;
        });
        table.replaceChildren(...entries);
    }
    const hasMould=viewingSaved ? savedHasMould : liveRows.some(row => row[8]!=='motion' && Number.isFinite(row[5]));
    const extra=chartElement('extra').value;
    chartElement('extraFigure').hidden=!viewingSaved || !extra;
    chartElement('extraCaption').textContent=chartElement('extra').selectedOptions[0].textContent;
    paint('motionChart',[[1,'#08765f'],[2,'#ac4b0b'],[3,'#565bb9']],view,from,until);
    paint('tempChart',hasMould?[[6,'#08765f'],[5,'#565bb9'],[7,'#a04c13']]:[[6,'#08765f'],[7,'#a04c13']],view,from,until);
    chartElement('extraLabel').hidden=!viewingSaved;
    if (viewingSaved && extra) paint('extraChart',[[Number(extra),'#08765f']],view,from,until);
    chartElement('mouldLegend').hidden=!hasMould;
    chartElement('zoomIn').disabled=view.span<=50;
    chartElement('fit').disabled=chartElement('zoomOut').disabled=view.span>=view.duration;
    syncViewerScroll(view.duration,view.span,position/1000);
    chartElement('extent').textContent=view.rows.length
        ? (view.start/1000).toFixed(2)+'–'+(view.end/1000).toFixed(2)+' s · '+(until-from).toLocaleString()+' samples in view'
        : 'Open a recording CSV, connect a logger, or try the demo.';
}

let savedHasMould=false;
for (const id of ['motionChart','tempChart','extraChart']) {
    enableDragPan(chartElement(id),()=>{
        const v=bounds();
        return v.span<v.duration?{first:v.first,last:v.first+v.duration}:null;
    },(left,span)=>{
        const v=bounds();
        if (v.duration<=span) return;
        position=1000*Math.min(1,Math.max(0,(left-v.first)/(v.duration-span)));
        redraw();
    });
    enableWheelZoom(chartElement(id),(factor,anchor)=>{
        const v=bounds();
        if (!v.duration) return;
        const {left,span}=anchoredZoom(v.start,v.end,v.first,v.first+v.duration,50,factor,anchor);
        if (span===v.span) return;
        if (span>=v.duration) { fitCharts();return; }
        windowMs=span;
        position=Math.max(0,Math.min(1000,1000*(left-v.first)/(v.duration-span)));
        redraw();
    });
}
chartElement('zoomIn').onclick=()=>{windowMs=Math.max(50,bounds().span/2);redraw()};
chartElement('zoomOut').onclick=()=>{const v=bounds();windowMs=v.span*2>=v.duration?Infinity:v.span*2;redraw()};
chartElement('fit').onclick=fitCharts;
chartElement('extra').onchange=redraw;
window.addEventListener('resize',redraw);

chartElement('rangePanel').ontoggle=redraw;
