'use strict';

const shakerSlots=['A','B'].map(letter=>({
    letter,picker:el('compare'+letter),source:'',rows:null,origin:0,interval:null,
    color:letter==='A'?'#08765f':'#8449a1'
}));
let comparisonVersion=0, sharedRange=null, fullRange=null, comparisonPlot=null;

function refreshComparisonPickers() {
    for (const {picker,letter} of shakerSlots) {
        const previous=picker.value;
        picker.replaceChildren(new Option('Select recording '+letter,''));
        for (const opt of sourcePicker.options) {
            if (opt.value!=='live') picker.add(new Option(opt.textContent,opt.value));
        }
        picker.value=previous;
    }
}

const syncCompareScroll=timeScrollbar('compareScroll',fraction=>{
    if (!comparisonPlot || !fullRange) return;
    const span=comparisonPlot.end-comparisonPlot.start;
    const start=fullRange[0]+fraction*(fullRange[1]-fullRange[0]-span);
    compareWindow(start,start+span);
});

function drawComparison() {
    if (el('comparePage').hidden) return;
    const {start=0,end=0,traces=[]}=comparisonPlot||{};
    const duration=fullRange?fullRange[1]-fullRange[0]:0, span=end-start;
    const zoomed=span>0 && span<duration-0.000001;
    el('compareChart').classList.toggle('canPan',zoomed && el('dragTrace').value==='pan');
    el('compareChart').classList.toggle('canAlign',el('dragTrace').value!=='pan');
    syncCompareScroll(duration,span,zoomed?(start-fullRange[0])/(duration-span):0);
    el('compareZoomIn').disabled=span<=2;
    el('compareZoomOut').disabled=el('compareAll').disabled=!zoomed;
    plotTraces(el('compareChart'),start,end,traces);
}

function clearComparison(message) {
    comparisonPlot=null;
    el('compareStatus').textContent=message;
    el('compareResults').replaceChildren();
    el('compareVerdict').textContent='';
    drawComparison();
}

function completeXYZ(row) {
    return row[8]!=='air' && Number.isFinite(row[1]) && Number.isFinite(row[2]) && Number.isFinite(row[3]);
}

function measureShaker(slot,start,end) {
    const rows=slot.rows, from=firstAt(rows,start+slot.origin), until=firstAt(rows,end+slot.origin+0.000001);
    const mean=[0,0,0];
    let count=0;
    for (let i=from;i<until;i++) {
        if (!completeXYZ(rows[i])) continue;
        count++;
        for (let j=0;j<3;j++) mean[j]+=rows[i][j+1];
    }

    for (let j=0;j<3;j++) mean[j]/=Math.max(1,count);
    const magnitude=row=>Math.hypot(row[1]-mean[0],row[2]-mean[1],row[3]-mean[2]);
    let energy=0,peak=0;
    for (let i=from;i<until;i++) {
        if (!completeXYZ(rows[i])) continue;
        const g=magnitude(rows[i]);
        peak=Math.max(peak,g);energy+=g*g;
    }
    return {peak,rms:Math.sqrt(energy/count),count,trace:{
        rows,from,until,interval:slot.interval,origin:slot.origin,color:slot.color,name:'Shaker '+slot.letter,unit:'g',
        value:magnitude,accepts:row=>row[8]!=='air'
    }};
}

function compareWindow(start,end) {
    if (!fullRange || !Number.isFinite(start) || !Number.isFinite(end) ||
        start<fullRange[0]-0.000001 || end>fullRange[1]+0.000001 || start>=end) {
        el('compareStatus').textContent='Choose a window within the full recording range.';
        return;
    }
    try {
        el('compareFrom').value=start/1000;
        el('compareTo').value=end/1000;
        el('compareResults').replaceChildren();
        el('compareVerdict').textContent='';
        const lo=sharedRange?Math.max(start,sharedRange[0]):end;
        const hi=sharedRange?Math.min(end,sharedRange[1]):start;
        const measures=shakerSlots.map(slot=>measureShaker(slot,lo,Math.max(lo,hi)));
        const comparable=hi>lo && measures.every(m=>m.count>=2);
        const traces=shakerSlots.map((slot,i)=>{
            const trace=comparable?measures[i].trace:measureShaker(slot,start,end).trace;
            trace.from=firstAt(slot.rows,start+slot.origin);
            trace.until=firstAt(slot.rows,end+slot.origin+0.000001);
            return trace;
        });
        comparisonPlot={start,end,traces};
        drawComparison();
        if (!comparable) {
            el('compareStatus').textContent='Peak and RMS need at least two overlapping motion samples per recording.';
            return;
        }
        el('compareStatus').textContent=(lo>start || hi<end)
            ? 'Peak and RMS use the overlap from '+(lo/1000).toFixed(3)+' to '+(hi/1000).toFixed(3)+' s.' : '';
        const winners={};
        for (const metric of ['peak','rms']) {
            const [a,b]=measures.map(m=>m[metric].toFixed(3));
            winners[metric]=a===b?'Equal at displayed precision':Number(a)>Number(b)?'Shaker A':'Shaker B';
        }
        for (const [i,m] of measures.entries()) {
            const slot=shakerSlots[i],tr=el('compareResults').insertRow();
            for (const text of [slot.letter+' · '+slot.picker.selectedOptions[0].textContent,
                m.peak.toFixed(3),m.rms.toFixed(3),m.count.toLocaleString()]) tr.insertCell().textContent=text;
        }
        el('compareVerdict').textContent='Higher RMS: '+winners.rms+'  ·  Higher peak: '+winners.peak;
    } catch (err) {clearComparison(err.message);}
}

function fitComparison() {
    if (!sharedRange) return;
    el('compareFrom').value=sharedRange[0]/1000;
    el('compareTo').value=sharedRange[1]/1000;
    compareWindow(...sharedRange);
}

async function loadComparison() {
    const version=++comparisonVersion;
    sharedRange=fullRange=null;
    el('alignNote').textContent='';
    for (const input of el('alignment').elements) input.disabled=true;
    hideCursor();
    for (const input of el('compareWindow').elements) input.disabled=true;
    const [a,b]=shakerSlots.map(slot=>slot.picker.value);
    if (!a || !b || a===b) {
        clearComparison('Select two different recordings to compare.');
        return;
    }
    clearComparison('Loading recordings…');
    try {
        const pair=await Promise.all(shakerSlots.map(slot=>
            slot.source===slot.picker.value && slot.rows ? slot.rows : recordingRows(slot.picker.value)));
        if (version!==comparisonVersion) return;
        pair.forEach((rows,i)=>{
            const slot=shakerSlots[i];
            slot.rows=rows;slot.source=slot.picker.value;
            const first=rows.find(completeXYZ),last=rows.findLast(completeXYZ);
            if (!first || first===last) throw Error('Shaker '+slot.letter+' has insufficient XYZ readings.');
            slot.interval=[first[0],last[0]];
            el('start'+slot.letter).max=last[0]/1000;
        });
        for (const input of el('alignment').elements) input.disabled=false;
        autoAlign(true);
    } catch (err) {if (version===comparisonVersion) clearComparison(err.message);}
}

function openComparison() {
    refreshComparisonPickers();
    if (shakerSlots.every(s=>s.interval && s.source===s.picker.value) && !el('autoAlign').disabled) { drawComparison();return; }
    const chosen=new Set(shakerSlots.map(s=>s.picker.value));
    for (const slot of shakerSlots) {
        if (slot.picker.value) continue;
        const index=recordings.findIndex((_,i)=>!chosen.has(String(i)));
        const fallback=[...sourcePicker.options].find(o=>o.dataset.csv && !chosen.has(o.value));
        const next=index>=0?String(index):recordings.length===0?fallback?.value:null;
        if (next) {slot.picker.value=next;chosen.add(next);}
    }
    void loadComparison();
}
el('compareOpen').onclick=()=>el('compareFiles').click();
el('compareFiles').onchange=()=>{
    const files=el('compareFiles').files,first=recordings.length;
    if (!files.length) return;
    addRecordings(files,false);
    if (files.length>=2) {
        shakerSlots[0].picker.value=String(first);
        shakerSlots[1].picker.value=String(first+1);
    } else (shakerSlots.find(s=>!s.picker.value)||shakerSlots[1]).picker.value=String(first);
    el('compareFiles').value='';
    void loadComparison();
};
for (const slot of shakerSlots) slot.picker.onchange=loadComparison;
el('compareFit').onclick=fitComparison;
el('compareAll').onclick=()=>compareWindow(...fullRange);
function zoomComparison(factor,anchor=0.5) {
    if (!comparisonPlot) return;
    const {start,end}=comparisonPlot;
    const {left,span}=anchoredZoom(start,end,fullRange[0],fullRange[1],2,factor,anchor);
    if (span===end-start) return;
    compareWindow(left,left+span);
}
enableWheelZoom(el('compareChart'),zoomComparison);
el('compareZoomIn').onclick=()=>zoomComparison(0.5);
el('compareZoomOut').onclick=()=>zoomComparison(2);
el('compareWindow').onsubmit=event=>{
    event.preventDefault();
    compareWindow(el('compareFrom').valueAsNumber*1000,el('compareTo').valueAsNumber*1000);
};
window.addEventListener('resize',drawComparison);
document.addEventListener('recordingschanged',refreshComparisonPickers);
function applyStarts(starts,message) {
    const previous=fullRange, view=comparisonPlot;
    shakerSlots.forEach((slot,i)=>{
        slot.origin=starts[i];
        el('start'+slot.letter).value=slot.origin/1000;
    });
    const start=Math.max(0,...shakerSlots.map(s=>s.interval[0]-s.origin));
    const end=Math.min(...shakerSlots.map(s=>s.interval[1]-s.origin));
    sharedRange=start<end?[start,end]:null;
    el('alignNote').textContent=message;
    hideCursor();
    fullRange=[Math.min(...shakerSlots.map(s=>-s.origin)),
        Math.max(...shakerSlots.map(s=>s.rows.at(-1)[0]-s.origin))];
    for (const input of el('compareWindow').elements) input.disabled=false;
    el('compareFit').disabled=!sharedRange;
    if (previous && view && (view.start>previous[0] || view.end<previous[1])) {
        const lo=Math.max(view.start,fullRange[0]),hi=Math.min(view.end,fullRange[1]);
        if (lo<hi) {compareWindow(lo,hi);return;}
    }
    compareWindow(...fullRange);
}

// Bin dynamic acceleration so different sample rates and shaker strengths
// can be matched on activity over time rather than on individual cycles.
function activityProfile(slot,width) {
    const [start,end]=slot.interval;
    const bins=new Float64Array(1+Math.floor((end-start)/width));
    const counts=new Uint32Array(bins.length);
    const mean=[0,0,0];
    let count=0;
    for (const row of slot.rows) {
        if (!completeXYZ(row)) continue;
        count++;
        for (let j=0;j<3;j++) mean[j]+=(row[j+1]-mean[j])/count;
    }
    for (const row of slot.rows) {
        if (!completeXYZ(row)) continue;
        const i=Math.floor((row[0]-start)/width);
        for (let j=0;j<3;j++) bins[i]+=(row[j+1]-mean[j])**2;
        counts[i]++;
    }
    // Average across nearby bins to match burst envelopes even when the
    // individual vibration cycles in the two runs have different phases.
    const radius=Math.min(Math.floor(bins.length/16),Math.ceil(125/width));
    return bins.map((_,i)=>{
        if (!counts[i]) return NaN;
        let sum=0,samples=0;
        for (let j=Math.max(0,i-radius);j<=Math.min(bins.length-1,i+radius);j++) {
            sum+=bins[j];samples+=counts[j];
        }
        return Math.sqrt(sum/samples);
    });
}

function estimateStarts() {
    // Bound the lag search for long runs and keep several readings per bin.
    const width=Math.max(20,...shakerSlots.map(s=>Math.ceil((s.interval[1]-s.interval[0])/1600)),
        ...shakerSlots.map(s=>Math.ceil(3*(s.interval[1]-s.interval[0])/Math.max(1,s.rows.length-1))));
    const [a,b]=shakerSlots.map(s=>activityProfile(s,width));
    const shorter=Math.min(a.length,b.length), required=Math.max(8,Math.ceil(shorter/2));
    const scores=[];
    let best=null;
    for (let lag=required-a.length;lag<=b.length-required;lag++) {
        let n=0,x=0,y=0,xx=0,yy=0,xy=0;
        for (let i=Math.max(0,-lag);i<Math.min(a.length,b.length-lag);i++) {
            const u=a[i],v=b[i+lag];
            if (!Number.isFinite(u) || !Number.isFinite(v)) continue;
            n++;x+=u;y+=v;xx+=u*u;yy+=v*v;xy+=u*v;
        }
        const vx=xx-x*x/n,vy=yy-y*y/n;
        if (n<required || !(vx>1e-10*xx && vy>1e-10*yy)) continue;
        const score=(xy-x*y/n)/Math.sqrt(vx*vy);
        scores.push({lag,score});
        if (!best || score>best.score) best={lag,score};
    }
    if (!best || best.score<0.75) return null;
    // Reject a second, similarly strong peak (common with repetitive bursts).
    const ambiguous=scores.some((p,i)=>Math.abs(p.lag-best.lag)>2 && p.score>=best.score-0.035 &&
        p.score>=(scores[i-1]?.score??-Infinity) && p.score>=(scores[i+1]?.score??-Infinity));
    if (ambiguous) return null;
    return {starts:[shakerSlots[0].interval[0]+Math.max(0,-best.lag)*width,
        shakerSlots[1].interval[0]+Math.max(0,best.lag)*width],width};
}

function autoAlign(newPair=false) {
    const match=estimateStarts();
    if (match) applyStarts(match.starts,'Matched shaker activity in '+match.width+' ms bins. Adjust either start to fine-tune.');
    else applyStarts(newPair?[0,0]:shakerSlots.map(s=>s.origin),'No clear activity match. Set the two starts manually.');
}

el('alignment').onsubmit=event=>{
    event.preventDefault();
    applyStarts(shakerSlots.map(s=>el('start'+s.letter).valueAsNumber*1000),'Manual alignment.');
};
el('autoAlign').onclick=()=>autoAlign();
el('resetStarts').onclick=()=>applyStarts([0,0],'Original recording times.');
