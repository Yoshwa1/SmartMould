'use strict';

let axisLimits = {};
const axisNames = {time:'Elapsed time (s)',motionChart:'Acceleration (g)',tempChart:'Temperature (°C)',extra4:'Total acceleration (g)',extra7:'Humidity (%)'};
const inputs = {};
for (const [axis,label] of Object.entries(axisNames)) {
    const group=document.createElement('div');
    group.className='axisRow';
    const title=document.createElement('span');
    title.textContent=label;
    group.append(title);
    inputs[axis]=['Minimum','Maximum'].map(name=>{
        const input=document.createElement('input');
        input.type='number';input.step='any';input.placeholder=name;
        input.setAttribute('aria-label',label+' '+name);
        group.append(input);
        return input;
    });
    chartElement('axisFields').append(group);
}

chartElement('axesButton').onclick=()=>{
    for (const [key,fields] of Object.entries(inputs)) {
        let limits=axisLimits[key];
        if (key==='time' && Number.isFinite(windowMs)) {
            const v=bounds();
            limits=[v.start/1000,v.end/1000];
        }
        fields.forEach((input,i)=>input.value=limits?limits[i]:'');
    }
    chartElement('axisError').textContent='';
    chartElement('axes').showModal();
};
chartElement('cancelAxes').onclick=()=>chartElement('axes').close();
chartElement('resetAxes').onclick=()=>{
    axisLimits={};
    fitCharts();
    chartElement('axes').close();
};
chartElement('axesForm').onsubmit=event=>{
    event.preventDefault();
    const next={};
    const message=chartElement('axisError');
    for (const [key,[low,high]] of Object.entries(inputs)) {
        if (!low.value && !high.value) continue;
        if (!low.value || !high.value || !(high.valueAsNumber>low.valueAsNumber)) {
            message.textContent='Enter a minimum below the maximum for '+axisNames[key]+'.';
            low.focus();return;
        }
        next[key]=[low.valueAsNumber,high.valueAsNumber];
    }
    const v=bounds();
    let span=Infinity, offset=1000;
    if (next.time) {
        const first=viewingSaved?0:v.rows[0]?.[0], last=v.rows.at(-1)?.[0];
        const [start,end]=next.time.map(x=>x*1000);
        if (!v.rows.length || start<first-0.001 || end>last+0.001) {
            message.textContent='Choose a time range within the current recording.';return;
        }
        span=Math.min(v.duration,end-start);
        offset=span<v.duration?1000*(start-first)/(v.duration-span):0;
        delete next.time;
    }
    axisLimits=next;windowMs=span;position=Math.max(0,Math.min(1000,offset));
    redraw();chartElement('axes').close();
};
