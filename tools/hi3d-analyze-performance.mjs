import fs from 'node:fs/promises';
import {pathToFileURL} from 'node:url';
// Caller supplies a compatible pure profile(samplesMs,{budgetMs}) module.
// The application records actual frame intervals, never a fabricated FPS.
const [input,output,modulePath,budgetText]=process.argv.slice(2);
if(!input||!output||!modulePath)throw Error('Usage: node tools/hi3d-analyze-performance.mjs input.jsonl output.json profile-module.mjs [explicit-target-budget-ms]');
const {profile}=await import(pathToFileURL(modulePath));
const rows=(await fs.readFile(input,'utf8')).trim().split('\n').filter(Boolean).map(JSON.parse);
const session=rows.findLast(r=>r.type==='session');
const windows=rows.filter(r=>r.type==='frames').map(r=>{
 const explicit=budgetText===undefined?0:Number(budgetText),budget=r.budgetMs>0?r.budgetMs:explicit;
 if(!(budget>0&&Number.isFinite(budget)))return {...r,analysis:'No measured XR period; provide an explicit engineering target to analyze this window.'};
 const safe=values=>{
  if(!values.every(v=>Number.isFinite(v)&&v>=0))throw Error('Invalid recorded duration; preserving source records.');
  const positive=values.filter(v=>v>0),belowTimerResolution=values.length-positive.length;
  const result=positive.length?profile(positive,{budgetMs:budget}):null;
  // Workload throughput must never be presented as headset frame rate.
  if(result)delete result.meanFps;
  return {recordedSamples:values.length,belowTimerResolution,positiveDurationStats:result};
 };
 return {phase:r.phase,count:r.frameIntervalsMs.length,budgetMs:budget,budgetSource:r.budgetMs>0?'XR predicted display period':'explicit engineering target, not measured XR period',intervals:safe(r.frameIntervalsMs),preRenderCpu:safe(r.preRenderCpuMs)};
});
await fs.writeFile(output,JSON.stringify({session,windows,scope:'Recorded CPU measurements only; no GPU timing or proof of headset FPS. No automatic quality change.'},null,2)+'\n');
process.stdout.write(`Analyzed ${windows.length} recorded CPU windows.\n`);
