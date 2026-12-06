'use strict';

const dragChart=el('compareChart');
let traceDrag=null;

function chooseTrace(state,x,y) {
    const choice=el('dragTrace').value;
    if (choice!=='nearest') return choice==='A'?0:1;
    const time=state.start+(x-state.left)/(state.right-state.left)*(state.end-state.start);
    const distances=state.traces.map(trace=>{
        const row=nearestTraceRow(trace,time+trace.origin);
        if (!row) return Infinity;
        const value=trace.value(row);
        const plotY=state.bottom-(value-state.min)/(state.max-state.min)*(state.bottom-state.top);
        return Number.isFinite(plotY)?Math.abs(plotY-y):Infinity;
    });
    return distances[0]<distances[1]?0:1;
}

dragChart.addEventListener('pointerdown',event=>{
    const state=plotStates.get(dragChart);
    if (el('dragTrace').value==='pan' || traceDrag || !event.isPrimary || event.button!==0 || !state?.paths?.length) return;
    const box=dragChart.getBoundingClientRect(), x=event.clientX-box.left,y=event.clientY-box.top;
    if (x<state.left || x>state.right || y<state.top || y>state.bottom) return;
    const index=chooseTrace(state,x,y);
    traceDrag={id:event.pointerId,x:event.clientX,index,state,origin:shakerSlots[index].origin,moved:false};
    dragChart.setPointerCapture(event.pointerId);
});

function previewShift(event) {
    const drag=traceDrag;
    if (!drag || event.pointerId!==drag.id) return;
    const pixels=event.clientX-drag.x;
    if (!drag.moved && Math.abs(pixels)<3) return;
    drag.moved=true;
    dragChart.classList.add('dragging');
    hideCursor();
    const {state,index}=drag;
    const msPerPixel=(state.end-state.start)/(state.right-state.left);
    drag.next=Math.round(drag.origin-pixels*msPerPixel);
    el('start'+shakerSlots[index].letter).value=drag.next/1000;
    const ctx=dragChart.getContext('2d');
    ctx.save();
    ctx.setTransform(1,0,0,1,0,0);
    ctx.clearRect(0,0,dragChart.width,dragChart.height);
    ctx.drawImage(state.grid,0,0);
    ctx.scale(state.scale,state.scale);
    ctx.beginPath();ctx.rect(state.left,state.top,state.right-state.left,state.bottom-state.top);ctx.clip();
    state.paths.forEach((path,i)=>{
        ctx.save();
        if (i===index) ctx.translate((drag.origin-drag.next)/msPerPixel,0);
        ctx.strokeStyle=state.traces[i].color;ctx.lineWidth=i===index?2:1.5;
        ctx.stroke(path);ctx.restore();
    });
    ctx.restore();
}
dragChart.addEventListener('pointermove',previewShift);

function finishDrag(commit) {
    const drag=traceDrag;
    if (!drag) return;
    traceDrag=null;
    if (dragChart.hasPointerCapture(drag.id)) dragChart.releasePointerCapture(drag.id);
    dragChart.classList.remove('dragging');
    if (!drag.moved) return;
    const slot=shakerSlots[drag.index];
    el('start'+slot.letter).value=slot.origin/1000;
    if (commit && plotStates.get(dragChart)===drag.state) {
        const starts=shakerSlots.map(s=>s.origin);
        starts[drag.index]=drag.next;
        const lo=Math.max(0,...shakerSlots.map((s,i)=>s.interval[0]-starts[i]));
        const hi=Math.min(...shakerSlots.map((s,i)=>s.interval[1]-starts[i]));
        if (hi>lo && shakerSlots.every((s,i)=>{
            let n=0;
            const end=firstAt(s.rows,hi+starts[i]+0.000001);
            for (let j=firstAt(s.rows,lo+starts[i]);j<end && n<2;j++) if (completeXYZ(s.rows[j])) n++;
            return n===2;
        })) {
            applyStarts(starts,'Shaker '+slot.letter+' aligned by dragging.');
            return;
        }
        el('alignNote').textContent='Keep at least two overlapping motion samples in each recording.';
    }
    drawComparison();
}

dragChart.addEventListener('pointerup',event=>{
    if (event.pointerId!==traceDrag?.id) return;
    previewShift(event);
    finishDrag(true);
});
for (const type of ['lostpointercapture','pointercancel']) {
    dragChart.addEventListener(type,event=>{if (event.pointerId===traceDrag?.id) finishDrag(false);});
}
document.addEventListener('keydown',event=>{
    if (event.key==='Escape' && traceDrag) {event.preventDefault();finishDrag(false);}
});
window.addEventListener('blur',()=>finishDrag(false));
window.addEventListener('resize',()=>finishDrag(false));
window.addEventListener('hashchange',()=>finishDrag(false));

enableDragPan(dragChart,()=>{
    if (el('dragTrace').value!=='pan' || !fullRange || !comparisonPlot) return null;
    return {first:fullRange[0],last:fullRange[1]};
},(left,span)=>{
    if (comparisonPlot.start!==left) compareWindow(left,left+span);
});
el('dragTrace').onchange=drawComparison;
