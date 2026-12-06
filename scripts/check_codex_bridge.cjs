// Developer-only client check: starts the installed app-server, never a model turn.
const {spawn}=require('node:child_process');
const {createInterface}=require('node:readline');
const assert=require('node:assert/strict');
const executable=process.argv[2];
if(!executable)throw new Error('Pass the installed codex.exe path');
const child=spawn(executable,['app-server','--stdio'],{windowsHide:true,stdio:['pipe','pipe','pipe']});
let counter=0,stderr='';const pending=new Map();
child.stderr.on('data',chunk=>{stderr=(stderr+chunk).slice(-4000);});
createInterface({input:child.stdout}).on('line',line=>{let value;try{value=JSON.parse(line)}catch{return}if(value.id!==undefined&&pending.has(value.id)){const item=pending.get(value.id);pending.delete(value.id);clearTimeout(item.timer);value.error?item.reject(Error(JSON.stringify(value.error))):item.resolve(value.result);}else if(value.id!==undefined&&value.method){child.stdin.write(JSON.stringify({id:value.id,error:{code:-32601,message:'Diagnostic client does not execute interactive requests'}})+'\n');}});
child.on('exit',()=>{for(const item of pending.values()){clearTimeout(item.timer);item.reject(Error('App-server exited'));}pending.clear();});
function rpc(method,params){return new Promise((resolve,reject)=>{const id=++counter;const timer=setTimeout(()=>{pending.delete(id);reject(Error('Timed out: '+method));},40000);pending.set(id,{resolve,reject,timer});child.stdin.write(JSON.stringify({id,method,params})+'\n');});}
(async()=>{try{
  await rpc('initialize',{clientInfo:{name:'oszso_diagnostic',title:'OSZSO connection check',version:'1.0'},capabilities:{experimentalApi:true}});
  child.stdin.write(JSON.stringify({method:'initialized'})+'\n');
  const inventory=await rpc('mcpServerStatus/list',{serverName:'oszso_gateway',detail:'toolsAndAuthOnly',limit:100});
  const server=inventory.data?.find(s=>s.name==='oszso_gateway');
  assert(server,'MCP server must be configured');
  assert(server.tools?.set_status&&server.tools?.get_status,server.toolsError||'Client could not discover ESP32 tools');
  console.log(JSON.stringify({nativeMcpDiscovery:true,tools:Object.keys(server.tools),toolsError:server.toolsError||null}));
  const info=await rpc('hooks/list',{cwds:[process.cwd()]});
  const entries=info.data||[];const hooks=entries.flatMap(e=>e.hooks||[]).filter(h=>h.server==='oszso_gateway');
  const errors=entries.flatMap(e=>e.errors||[]);assert.deepEqual(errors,[]);
  assert.equal(hooks.length,7,'Expected seven MCP lifecycle hooks');
  console.log(JSON.stringify({recognizedHooks:hooks.map(h=>({event:h.eventName,type:h.handlerType,trust:h.trustStatus,enabled:h.enabled})),configurationErrors:errors}));
}catch(error){console.error(error.message);if(stderr)console.error(stderr.replace(/https?:\/\/\S+/g,'[url]'));process.exitCode=1;}finally{child.stdin.end();child.kill();}})();
