// Local two-browser smoke. Requires the built web/dist, multiplayer_engine,
// Playwright and a Python environment containing multiplayer/requirements.txt.
const fs=require('node:fs'),path=require('node:path'),http=require('node:http');
const {spawn}=require('node:child_process'),{once}=require('node:events');
const {chromium}=require('playwright');
const root=path.resolve(__dirname,'..'),dist=path.join(root,'web/dist');
const site=http.createServer((req,res)=>{
 const url=new URL(req.url,'http://localhost');
 if(url.pathname.endsWith('/api.php')||url.pathname.endsWith('/language.php')){
  res.setHeader('Content-Type','application/json');
  res.end(JSON.stringify({language:'en',csrf:'test',username:null}));return;
 }
 const file=path.join(dist,url.pathname==='/'?'index.html':url.pathname);
 if(!file.startsWith(dist+path.sep)||!fs.existsSync(file)||!fs.statSync(file).isFile()){
  res.writeHead(404);res.end();return;
 }
 const mime={'.html':'text/html','.js':'text/javascript','.wasm':'application/wasm','.css':'text/css'};
 res.setHeader('Content-Type',mime[path.extname(file)]||'application/octet-stream');
 fs.createReadStream(file).pipe(res);
});
async function listen(server){
 server.listen(0,'127.0.0.1');await once(server,'listening');return server.address().port;
}
(async()=>{
 let service,browser;
 try{
  const origin='http://127.0.0.1:'+await listen(site);
  const probe=http.createServer(),port=await listen(probe);probe.close();
  service=spawn(process.env.PYTHON||'python3',['multiplayer/server.py','--engine','./multiplayer_engine',
    '--ws-port',String(port),'--tcp-port','0','--origin',origin],{cwd:root,stdio:['ignore','pipe','inherit']});
  const [msg]=await once(service.stdout,'data',{signal:AbortSignal.timeout(15000)});
  if(!msg.toString().includes('Multiplayer ready'))throw Error('Local service unavailable');
  browser=await chromium.launch({executablePath:process.env.CHROME||undefined,args:['--mute-audio']});
  const pages=await Promise.all([0,1].map(async()=>{
   const p=await browser.newPage({locale:'en-US',viewport:{width:1280,height:840}});
   await p.goto(origin);
   await p.locator('[data-party="coop"]:enabled').waitFor();
   await p.evaluate(port=>{
    const meta=document.createElement('meta');
    meta.name='tv-multiplayer-url';meta.content='ws://127.0.0.1:'+port;document.head.prepend(meta);
    const render=window.tvFrame;
    window.tvFrame=(cells,w,h)=>{
     window.testFrame=Array.from({length:w*h},(_,i)=>String.fromCodePoint(cells[4*i])).join('');
     render(cells,w,h);
    };
   },port);
   return p;
  }));
  const [a,b]=pages;
  for(const mode of ['coop','race']){
   await a.locator('[data-party="'+mode+'"]').click();
   await a.waitForFunction(()=>/ROOM [0-9]{6}/.test(window.testFrame));
   const code=await a.evaluate(()=>window.testFrame.match(/ROOM ([0-9]{6})/)[1]);
   await b.locator('[data-party="join"]').click();
   for(const digit of code)await b.keyboard.press('Digit'+digit);
   if(mode==='coop')await b.keyboard.press('ArrowDown');
   await b.keyboard.press('Enter');
   for(const p of pages){
    await p.waitForFunction(()=>window.testFrame.includes('X blackout'));
    await p.keyboard.press('x');
   }
   for(const p of pages)await p.waitForFunction(()=>window.testFrame.includes('BLACKOUT 1/6'));
   if(mode==='coop'){
    await a.keyboard.press('e');
    await a.waitForFunction(()=>window.testFrame.includes('Rescue used'));
   }
   if(await a.evaluate(()=>window.testFrame.includes('P pause')))throw Error('Incorrect timed controls');
   if(process.env.TV_SHOTS)await a.locator('#game').screenshot({path:path.join(process.env.TV_SHOTS,mode+'.png')});
   for(const p of pages)await p.keyboard.press('m');
   console.log('PASS two Chromium clients entered blackout '+mode+' from the web lobby');
  }
  await a.locator('#start').click();
  await a.waitForFunction(()=>document.querySelector('#start').hidden);
  await a.keyboard.press('m');
  await a.waitForFunction(()=>window.testFrame.includes('B puzzles'));
  for(const [key,title] of [['b','PUZZLE 1/6'],['e','ESCAPE 1/6'],['x','ESCAPE ∞ 1']]){
   await a.keyboard.press(key);
   await a.waitForFunction(label=>window.testFrame.includes(label),title);
   await a.keyboard.press('m');
   await a.waitForFunction(()=>window.testFrame.includes('B puzzles'));
   console.log('PASS browser shortcut '+key+' opens '+title+' and returns');
  }
 }finally{
  await browser?.close();service?.kill();site.close();
 }
})().catch(error=>{console.error(error);process.exitCode=1;});
