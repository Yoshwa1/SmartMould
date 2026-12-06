'use strict';

const plotStates=new WeakMap();
const cursor=document.createElement('div');
cursor.className='plotCursor';
const cursorValues=document.createElement('div');
cursorValues.className='cursorValues';
cursor.append(cursorValues);
cursor.hidden=true;
let pointedChart=null, pointerX=0;

function anchoredZoom(start,end,first,last,minSpan,factor,anchor) {
    const span=Math.min(last-first,Math.max(minSpan,(end-start)*factor));
    const left=Math.max(first,Math.min(last-span,start+((end-start)-span)*anchor));
    return {left,span};
}

// Move the viewport by the time represented by the pointer displacement.
function enableDragPan(chart,getRange,panTo) {
    let gesture=null,frame=0;
    function move() {
        frame=0;
        const range=getRange();
        if (!range || !gesture) return;
        const left=Math.min(range.last-gesture.span,Math.max(range.first,
            gesture.start-(gesture.x-gesture.down)*gesture.msPerPixel));
        panTo(left,gesture.span);
    }
    chart.addEventListener('pointerdown',event=>{
        if (gesture || !event.isPrimary || event.button!==0) return;
        const range=getRange(), state=plotStates.get(chart);
        if (!range || !state || !chart.classList.contains('canPan')) return;
        const box=chart.getBoundingClientRect(),x=event.clientX-box.left,y=event.clientY-box.top;
        if (x<state.left || x>state.right || y<state.top || y>state.bottom) return;
        const span=state.end-state.start;
        gesture={id:event.pointerId,down:event.clientX,x:event.clientX,start:state.start,span,
            msPerPixel:span/(state.right-state.left),moved:false};
        chart.setPointerCapture(event.pointerId);
    });
    chart.addEventListener('pointermove',event=>{
        if (event.pointerId!==gesture?.id) return;
        gesture.x=event.clientX;
        if (!gesture.moved && Math.abs(gesture.x-gesture.down)<3) return;
        gesture.moved=true;
        chart.classList.add('dragging');
        hideCursor();
        if (!frame) frame=requestAnimationFrame(move);
    });
    function finish(event) {
        if (!gesture || (event.pointerId!=null && event.pointerId!==gesture.id)) return;
        cancelAnimationFrame(frame);frame=0;
        if (event.type==='pointerup' && gesture.moved) {
            gesture.x=event.clientX;
            move();
        }
        const id=gesture.id;
        gesture=null;
        chart.classList.remove('dragging');
        if (chart.hasPointerCapture(id)) chart.releasePointerCapture(id);
    }
    for (const type of ['pointerup','pointercancel','lostpointercapture']) chart.addEventListener(type,finish);
    window.addEventListener('blur',finish);
    window.addEventListener('hashchange',finish);
}

function enableWheelZoom(chart,zoom) {
    chart.addEventListener('wheel',event=>{
        if (!event.deltaY || event.ctrlKey || event.metaKey || event.buttons) return;
        const state=plotStates.get(chart);
        if (!state || state.end<=state.start) return;
        const box=chart.getBoundingClientRect(), x=event.clientX-box.left, y=event.clientY-box.top;
        if (x<state.left || x>state.right || y<state.top || y>state.bottom) return;
        event.preventDefault();
        const unit=event.deltaMode===1?16:event.deltaMode===2?box.height:1;
        const factor=2**Math.max(-2,Math.min(2,event.deltaY*unit/300));
        zoom(factor,(x-state.left)/(state.right-state.left));
    },{passive:false});
}

function hideCursor() {
    cursor.hidden=true;
    pointedChart=null;
}

function nearestTraceRow(trace,time) {
    const {rows,from,until}=trace;
    if (trace.interval && (time<trace.interval[0] || time>trace.interval[1])) return null;
    let after=Math.max(from,Math.min(until,firstAt(rows,time))), before=after-1;
    while (before>=from && !trace.accepts(rows[before])) before--;
    while (after<until && !trace.accepts(rows[after])) after++;
    if (before<from) return after<until?rows[after]:null;
    if (after===until) return rows[before];
    return time-rows[before][0]<=rows[after][0]-time?rows[before]:rows[after];
}

function updateCursor(chart,x) {
    const state=plotStates.get(chart);
    if (chart.classList.contains('dragging')) return;
    if (!state || x<state.left || x>state.right) { hideCursor();return; }
    const {left,right,start,end,traces}=state;
    const time=start+(x-left)/(right-left)*(end-start);
    pointedChart=chart;
    pointerX=x;
    const lines=['Cursor '+(time/1000).toFixed(3)+' s'];
    for (const trace of traces) {
        const row=trace.hasData?nearestTraceRow(trace,time+(trace.origin||0)):null;
        const value=row?trace.value(row):NaN;
        lines.push(Number.isFinite(value)
            ? trace.name+'  '+value.toFixed(trace.unit==='g'?3:2)+' '+trace.unit+' @ '+(row[0]/1000).toFixed(3)+' s'
            : trace.name+'  —');
    }
    chart.parentElement.append(cursor);
    cursor.hidden=false;
    cursor.style.left=chart.offsetLeft+x+'px';
    cursor.style.top=chart.offsetTop+14+'px';
    cursor.style.height=Math.max(0,chart.clientHeight-40)+'px';
    cursorValues.classList.toggle('onLeft',x>chart.clientWidth/2);
    cursorValues.textContent=lines.join('\n');
}

function plotTraces(chart,start,end,traces,limits,rhLimits) {
    const w=chart.clientWidth,h=chart.clientHeight,scale=devicePixelRatio||1;
    chart.width=Math.round(w*scale);
    chart.height=Math.round(h*scale);
    const ctx=chart.getContext('2d');
    ctx.scale(scale,scale);
    const left=53,right=w-52,top=14,bottom=h-26;
    if (!plotStates.has(chart)) {
        chart.addEventListener('pointermove',event=>updateCursor(chart,event.clientX-chart.getBoundingClientRect().left));
        chart.addEventListener('pointerdown',event=>updateCursor(chart,event.clientX-chart.getBoundingClientRect().left));
        chart.addEventListener('pointerleave',hideCursor);
    }
    const state={left,right,top,bottom,start,end,traces};
    plotStates.set(chart,state);
    let low=Infinity,high=-Infinity,hasRight=false;
    for (const trace of traces) {
        trace.hasData=false;
        for (let i=trace.from;i<trace.until;i++) {
            const value=trace.value(trace.rows[i]);
            if (!Number.isFinite(value)) continue;
            trace.hasData=true;
            if (trace.right) { hasRight=true;break; }
            low=Math.min(low,value);high=Math.max(high,value);
        }
    }
    const hasLeft=low!==Infinity;
    ctx.font='12px Segoe UI, sans-serif';ctx.fillStyle='#455b55';
    if (!hasLeft && !hasRight) {
        ctx.fillText('No readings in view',left,h/2);
        if (pointedChart===chart) hideCursor();
        return;
    }
    const pad=(high-low)*0.06||0.05;
    const [min,max]=limits||[low-pad,high+pad];
    const [rhMin,rhMax]=rhLimits||[0,100];
    const yTicks=Math.max(2,Math.min(6,Math.floor((bottom-top)/40)));
    for (let i=0;i<=yTicks;i++) {
        const f=i/yTicks,y=top+(bottom-top)*f;
        ctx.beginPath();ctx.strokeStyle='#dce4e5';ctx.moveTo(left,y);ctx.lineTo(right,y);ctx.stroke();
        ctx.fillStyle='#455b55';
        if (hasLeft) ctx.fillText((max-(max-min)*f).toFixed(2),2,y+4);
        if (hasRight) {ctx.fillStyle='#a04c13';ctx.fillText((rhMax-(rhMax-rhMin)*f).toFixed(1),right+5,y+4);}
    }
    const xTicks=Math.max(2,Math.min(10,Math.floor((right-left)/120)));
    ctx.fillStyle='#455b55';ctx.textAlign='center';
    for (let i=0;i<=xTicks;i++) {
        const f=i/xTicks,x=left+(right-left)*f;
        ctx.beginPath();ctx.strokeStyle='#edf1f2';ctx.moveTo(x,top);ctx.lineTo(x,bottom);ctx.stroke();
        ctx.fillText(((start+(end-start)*f)/1000).toFixed(2)+' s',x,bottom+18);
    }
    if (chart.id==='compareChart') {
        // Repaint the cached paths during dragging, even for very large CSVs.
        state.grid=document.createElement('canvas');
        state.grid.width=chart.width;state.grid.height=chart.height;
        state.grid.getContext('2d').drawImage(chart,0,0);
        Object.assign(state,{min,max,paths:[],scale});
    }
    ctx.save();ctx.beginPath();ctx.rect(left,top,right-left,bottom-top);ctx.clip();
    for (const trace of traces) {
        const lo=trace.right?rhMin:min, hi=trace.right?rhMax:max;
        const path=new Path2D();ctx.strokeStyle=trace.color;ctx.lineWidth=1.5;
        // Bound canvas path size on long, high-rate runs. Retain both extrema
        // within every pixel column. Readouts and statistics use original rows.
        const dense=trace.until-trace.from>4*(right-left);
        let connected=false,column=-1,lowY=0,highY=0,lastY=0;
        function finishColumn() {
            if (column<0) return;
            path.lineTo(column,lowY);path.lineTo(column,highY);path.lineTo(column,lastY);
            column=-1;
        }
        for (let i=trace.from;i<trace.until;i++) {
            const row=trace.rows[i];
            if (!trace.accepts(row)) continue;
            const value=trace.value(row);
            if (!Number.isFinite(value)) { finishColumn();connected=false;continue; }
            const x=left+(row[0]-(trace.origin||0)-start)/Math.max(1,end-start)*(right-left);
            const y=bottom-(value-lo)/(hi-lo)*(bottom-top);
            if (dense && Math.floor(x)===column) {
                lowY=Math.min(lowY,y);highY=Math.max(highY,y);lastY=y;continue;
            }
            finishColumn();
            if (!connected) path.moveTo(x-0.5,y);
            path.lineTo(x,y);connected=true;
            if (dense) {column=Math.floor(x);lowY=highY=lastY=y;}
        }
        finishColumn();
        ctx.stroke(path);
        if (state.paths) state.paths.push(path);
    }
    ctx.restore();
    if (pointedChart===chart) updateCursor(chart,pointerX);
}
