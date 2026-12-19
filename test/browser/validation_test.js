'use strict';
// Node-only regression for the browser import validator. Reference fixtures are
// synthetic; generated independently of the C++ scheduler, not benchmark data.
const assert=require('assert').strict,fs=require('fs'),path=require('path'),vm=require('vm');  // 不用 node: 前缀，兼容 Node 12
const root=path.resolve(__dirname,'../..');
const code=fs.readFileSync(path.join(root,'visualization/dashboard.js'),'utf8');
const ctx=vm.createContext({});vm.runInContext(code.slice(0,code.indexOf('function el(')),ctx);
const parse=vm.runInContext('parseBundle',ctx);
const policies=['Priority','FIFO','Shortest','Critical'];
let seed=20261214;function rand(n){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed%n;}
const field=x=>'"'+String(x).split('"').join('""')+'"';  // 不用 replaceAll，兼容 Node 12
const csv=(header,rows)=>header+'\n'+rows.map(row=>row.map(field).join(',')).join('\n')+'\n';
function fixture(n,edges,duration,priority,m,policy){
 const id=i=>'T'+i, pred=Array.from({length:n},()=>[]),succ=Array.from({length:n},()=>[]);
 for(const [u,v] of edges){pred[v].push(u);succ[u].push(v);}
 const es=Array(n).fill(0),rank=Array(n).fill(0),ls=Array(n).fill(0);let work=0;
 // Edges go from lower to higher index; independent DP reference.
 for(let u=0;u<n;u++){work+=duration[u];for(const p of pred[u])es[u]=Math.max(es[u],es[p]+duration[p]);}
 const critical=Math.max(...es.map((v,u)=>v+duration[u]));
 for(let u=n-1;u>=0;u--){rank[u]=duration[u]+Math.max(0,...succ[u].map(v=>rank[v]));ls[u]=critical-rank[u];}
 const selected=new Set();let u=rank.indexOf(critical);while(u!==-1){selected.add(u);const next=succ[u].find(v=>rank[u]===duration[u]+rank[v]);u=next===undefined?-1:next;}  // 不用 ??，兼容 Node 12
 function sim(p){const finish=Array(n).fill(-1),cpus=Array(m).fill(0),rows=[];let now=0,peak=0,wait=0;
  const key=(u,r)=>p==='Priority'?priority[u]:p==='FIFO'?r:p==='Shortest'?duration[u]:-rank[u];
  while(rows.length<n){let ready=[];for(let u=0;u<n;u++)if(finish[u]<0&&pred[u].every(v=>finish[v]>=0&&finish[v]<=now))ready.push([u,Math.max(0,...pred[u].map(v=>finish[v]))]);peak=Math.max(peak,ready.length);ready.sort((a,b)=>key(...a)-key(...b)||a[0]-b[0]);for(let k=0;k<m&&ready.length;k++)if(cpus[k]<=now){const [u,r]=ready.shift();finish[u]=cpus[k]=now+duration[u];wait+=now-r;rows.push([id(u),k+1,r,now,finish[u],now-r]);}if(rows.length<n)now=Math.min(...cpus.filter(x=>x>now));}
  return {policy:p,makespan:Math.max(...finish),wait,peak,rows};}
 const all=policies.map(sim),chosen=all[policies.indexOf(policy)],bound=Math.max(critical,Math.ceil(work/m));
 const best=(a,b)=>all.slice().sort((x,y)=>x[a]-y[a]||x[b]-y[b]||policies.indexOf(x.policy)-policies.indexOf(y.policy))[0].policy;
 const f=new Map();f.set('tasks.csv',csv('id,name,duration,priority',duration.map((d,u)=>[id(u),u===0?'中文,"任务"':id(u),d,priority[u]])));f.set('deps.csv',edges.length?csv('from,to',edges.map(([u,v])=>[id(u),id(v)])):'from,to\n');
 f.set('schedule.csv',csv('id,cpu,ready,start,finish,wait',chosen.rows));
 f.set('metrics.csv',csv('metric,value',Object.entries({policy,processors:m,makespan:chosen.makespan,total_wait:chosen.wait,average_wait:chosen.wait/n,peak_ready:chosen.peak,critical_length:critical,lower_bound:bound,utilization:work/(m*chosen.makespan),validation:'PASS'})));
 f.set('critical.csv',csv('id,earliest,latest,slack,on_selected_path',es.map((v,u)=>[id(u),v,ls[u],ls[u]-v,Number(selected.has(u))])));
 f.set('comparison.csv',csv('policy,makespan,total_wait,peak_ready,gap,fastest,least_wait',all.map(x=>[x.policy,x.makespan,x.wait,x.peak,x.makespan-bound,Number(x.policy===best('makespan','wait')),Number(x.policy===best('wait','makespan'))])));return f;
}
let good=0;for(let t=0;t<100;t++){let n=1+rand(25),e=[];for(let u=0;u<n;u++)for(let v=u+1;v<n;v++)if(rand(5)===0)e.push([u,v]);let d=Array.from({length:n},()=>1+rand(20)),p=Array.from({length:n},()=>1+rand(10));for(const m of [1,2,3,8])for(const pol of policies){assert.equal(parse(fixture(n,e,d,p,m,pol)).tasks.length,n);good++;}}
const f=fixture(4,[[0,2],[1,2],[2,3]],[3,2,5,2],[2,1,1,3],2,'Critical');
function reject(name,file,mutate){const copy=new Map(f);copy.set(file,mutate(copy.get(file)));assert.throws(()=>parse(copy),undefined,name);}
reject('header field spoof','tasks.csv',s=>s.replace('id,name,duration,priority','"id,name",duration,priority'));
reject('critical ES spoof','critical.csv',s=>s.replace('"T1","0","1","1","0"','"T1","1","1","0","0"'));
reject('negative decimal format','metrics.csv',s=>s.replace('"average_wait","0"','"average_wait","0x0"'));
// Peak must be independently reconstructed, even when metrics and comparison agree.
const peak=new Map(f);peak.set('metrics.csv',peak.get('metrics.csv').replace('"peak_ready","2"','"peak_ready","3"'));peak.set('comparison.csv',peak.get('comparison.csv').replace(/("Critical","\d+","\d+",)"2"/,'$1"3"'));assert.throws(()=>parse(peak),undefined,'coordinated peak tampering');
console.log(`${good} independently generated valid bundles accepted; 4 malformed/tampered bundles rejected`);
if(process.argv[2]){
 const dir=process.argv[2];let count=0;
 for(const folder of fs.readdirSync(dir,{withFileTypes:true}).filter(x=>x.isDirectory())){
  const f=new Map();for(const name of ['tasks.csv','deps.csv','schedule.csv','metrics.csv','critical.csv','comparison.csv'])f.set(name,fs.readFileSync(path.join(dir,folder.name,name),'utf8'));
  const d=parse(f);assert(d.dag&&d.metrics&&d.metrics.validation==='PASS');count++;
 }
 assert.equal(count,320);console.log(`${count} actual C++ bundles accepted by the browser validator`);
}
