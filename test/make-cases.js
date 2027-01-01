// Writes the app's own answers for the C++ test. Run with test/make-cases.sh (macOS only).
function run(argv){
 ObjC.import('Foundation');
 const read=p=>$.NSString.stringWithContentsOfFileEncodingError(p,4,null).js,write=(p,s)=>$(s).writeToFileAtomicallyEncodingError(p,true,4,null);
 const html=read('app/drum-name-assistant.html');let js=html.slice(html.lastIndexOf('<script>')+8);js=js.slice(0,js.indexOf('// ---------- Reading note lists ----------'));
 const X=new Function('localStorage','document',js+';return{S,mergePlan,mainRow,stdList,kitObj:k=>({format:"drum-names-kit",version:1,name:k.name,vendor:k.vendor,notes:k.rows.map(r=>({note:r.note,name:r.name,std:r.std,main:!!(r.std&&mainRow(k,r.std)===r)}))})}')({getItem:()=>null,setItem(){}},{});
 const{S,mergePlan,mainRow,stdList}=X,q=JSON.stringify,[ez,ggd]=S.kits,ids=k=>[...new Set(k.rows.map(r=>r.std).filter(Boolean))];
 S.kits[0].id='ez';S.kits[1].id='ggd';S.sel=S.src='ez';S.tgt='ggd';
 const cpp=a=>'{'+a.map(q).join(',')+'}';
 write('test/TestData.h','// Made by test/make-cases.sh from the app. Do not edit.\n#include "../Source/DrumCore.h"\ninline dc::Project testProject(){dc::Project p;\n'+S.std.map(p=>`p.parts.push_back({${q(p.id)},${q(p.name)},${q(p.group)},${cpp(p.fb)},{${p.arts.map(a=>`{${q(a.id)},${q(a.name)},${cpp(a.fb)}}`).join(',')}}});\n`).join('')
  +S.kits.map(k=>`p.kits.push_back({${q(k.id)},${q(k.name)},${q(k.vendor)},{${k.rows.map(r=>`{${r.note},${q(r.name)},${q(r.std)},${!!r.main}}`).join(',')}}});\n`).join('')+'p.ovr["ez>ggd"]["tom-rack-3:center"]="floor-tom-1:center";\np.ovr["ez>ggd"]["ride:choke"]="-";\nreturn p;}\n');
 const has=new Set(ids(ggd)),plan=mergePlan(ids(ez),has),out={};
 for(const r of ez.rows){let x=plan[r.std];if(r.std=='tom-rack-3:center')x={to:'floor-tom-1:center',how:'chosen'};if(r.std=='ride:choke')x={to:null,how:'silent'};out[r.note]=[x.to?mainRow(ggd,x.to).note:-1,x.how,x.to||'']}
 write('test/expected.json',q(out)+'\n');
 // Made-up kits of every size, so the two copies of the logic are compared on far more than the built-in maps.
 let seed=7;const rnd=n=>(seed=(seed*48271)%2147483647)%n,all=stdList().map(x=>x.id),lines=[];
 const some=()=>{const parts=new Set(S.std.filter(()=>rnd(10)<6).map(p=>p.id)),deep=1+rnd(9);return all.filter((id,i)=>parts.has(id.split(':')[0])&&(rnd(10)<deep))};
 for(let i=0;i<600;i++){const a=some(),b=some(),p=mergePlan(a,new Set(b));lines.push(a.join(' ')+'|'+b.join(' ')+'|'+a.map(x=>p[x].to||'-').join(' '))}
 // EZdrummer 3 on every other built-in kit, and each of them on GGD.
 const maps=new Function(read('app/maps.js')+';return DRUM_MAPS')().map(k=>({id:k.id,name:k.name,vendor:k.vendor,rows:k.rows.map(([note,name,std,main])=>({note,name,std,main:!!main,sug:false}))})),known=new Set(all);
 for(const k of maps){const bad=k.rows.find(r=>!known.has(r.std)||!(r.note>=0&&r.note<=127));if(bad||k.rows.length==0)throw Error('Bad map '+k.name+' '+q(bad));
  for(const[a,b]of[[ids(ez),ids(k)],[ids(k),ids(ggd)]]){const p=mergePlan(a,new Set(b));lines.push(a.join(' ')+'|'+b.join(' ')+'|'+a.map(x=>p[x].to||'-').join(' '))}}
 write('test/merge-cases.txt',lines.join('\n')+'\n');
 // The built-in maps as files.
 const f=(n,o)=>write('kits/'+n,JSON.stringify(o,null,1)+'\n');
 f('EZdrummer 3 Main Room.drumnames.json',X.kitObj(ez));f('GGD One Kit Wonder Metal.drumnames.json',X.kitObj(ggd));f('standard.drumnames.json',{format:'drum-names-standard',version:1,parts:S.std});
 const all160=[...S.kits,...maps];if(new Set(all160.map(k=>k.id)).size!=all160.length)throw Error('Two maps share an ID');
 write('kits/presets.project.json','{"format":"drum-names-project","version":1,"std":'+q(S.std)+',"kits":[\n'+all160.map(k=>q(k)).join(',\n')+'\n],"src":"ez","tgt":"ggd","ovr":{},"oct":'+q(S.oct)+'}\n');
 const show=(n,a,b)=>{const p=mergePlan(a,new Set(b)),g={};for(const x of a)if(p[x].how!='exact')g[x]=p[x].to||'SILENT';return n+'\n  '+Object.entries(g).map(([k,v])=>k+' > '+v).join('\n  ')};
 const H=s=>s.split(' ').map(x=>/:/.test(x)?x:x+(/tom/.test(x)?':center':':hit'));
 return [show('EZ3 on GGD',ids(ez),ids(ggd)),show('GGD on EZ3',ids(ggd),ids(ez)),show('5 toms 4 crashes on a small kit',ids(ez),H('kick snare:center hihat:closed-tip hihat:open tom-rack-1 floor-tom-1 crash-1 ride:bow')),show('no crash, no ride',ids(ggd),H('kick snare:center hihat:closed-tip china-1 tom-rack-1')),show('2 racks to rack+floor',H('tom-rack-1 tom-rack-2'),H('tom-rack-1 floor-tom-1'))].join('\n')}
