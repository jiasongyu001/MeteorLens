R"ML(<!doctype html><html lang="zh"><meta charset="utf-8">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; style-src 'unsafe-inline';script-src 'unsafe-inline';img-src data:">
<style>
*{box-sizing:border-box}body{margin:0;background:#10151e;color:#edf3ff;font:14px -apple-system,sans-serif;height:100vh;display:flex;flex-direction:column;user-select:none}header,footer,.bar{display:flex;align-items:center;gap:9px;padding:15px 20px;flex-wrap:wrap}header,footer,aside{background:#19212f}strong{font-size:18px;letter-spacing:1px;margin-right:auto}button,select{font:inherit;border:1px solid #384861;border-radius:8px;color:inherit;padding:9px 12px;background:#253246;cursor:pointer}button:hover{filter:brightness(1.2)}button:disabled{opacity:.4}button.y{background:#60e7ca;color:#102329;font-weight:600}button.n{color:#ffacb6}main{display:flex;flex:1;min-height:0}aside{width:245px;overflow:auto;padding:9px}aside button{width:100%;text-align:left;border:none;background:none;display:flex;justify-content:space-between;font-size:13px}aside button.on{background:#27516a}section{display:flex;flex:1;flex-direction:column;min-width:0}.canvas{flex:1;min-height:0;position:relative;margin:0 18px;background:#090d14;border-radius:10px;display:grid;place-items:center;color:#a4b3c9}.canvas img{position:absolute;inset:0;width:100%;height:100%;object-fit:contain}#note{margin:10px 20px;color:#9eb5d4;overflow-wrap:anywhere}#who{margin-right:auto}b{color:#60e7ca}footer{justify-content:center}#mask{position:fixed;inset:0;background:#040910bd;display:grid;place-items:center}#mask>div{background:#1c283b;padding:26px;border-radius:16px;max-width:80vw;line-height:2;overflow-wrap:anywhere}#mask[hidden], [hidden]{display:none!important}progress{width:350px;accent-color:#60e7ca}small{font-size:12px;color:#a6bdd8}
#folders{max-height:110px;overflow:auto;flex:none;white-space:pre-wrap;overflow-wrap:anywhere;word-break:break-all;user-select:text;padding:6px 20px;color:#b3cae2;line-height:1.55}#folders:empty{display:none}input[type=number]{width:48px;background:#263548;color:white;border:1px solid #455672;border-radius:5px;padding:5px}#ring{border:1.5px solid white;position:absolute;border-radius:50%;pointer-events:none;transform:translate(-50%,-50%)}.canvas{overflow:hidden}#mask{z-index:4}.bar{gap:6px}#who{max-width:360px;text-overflow:ellipsis;overflow:hidden;white-space:nowrap}</style>
<header><button id="ph" class="y" onclick="switchTo(false)">照片模式</button><button id="vi" onclick="switchTo(true)">视频模式</button><button id="src" onclick="call('source')">选择照片文件夹</button><button onclick="clearFolders()">清空目录</button><button onclick="run()">开始检测</button><button id="out" onclick="call('dest')">选择输出位置</button><button class="y" onclick="finish()">导出已保留</button></header>
<div id="folders"></div><main><aside id="list"></aside><section><div class="bar"><span id="who">等待素材</span><select id="mode" onchange="filterRows();this.blur()"><option>精简候选</option><option selected>标准检测</option><option>深度找回</option><option>全部线索</option></select><span hidden id="prefs">前 <input type="number" id="pre" min="0" max="600" value="2"> 秒　后 <input type="number" id="post" min="0" max="600" value="2"> 秒　<label><input type="checkbox" id="merge" checked> 合并重叠</label></span><button onclick="swap()" id="view">查看全图</button><button onclick="light()">提亮预览</button></div>
<div class="canvas"><span id="blank">选择一个或多个素材文件夹，优先读取 JPG</span><img id="photo" hidden><div id="ring" hidden></div></div><div id="note">同名 RAW 会随照片一同复制，原始文件保持不变。</div></section></main>
<footer><button onclick="go(at-1)">上一条 ↑</button><button class="y" onclick="vote(1)">是流星 Enter / Y</button><button class="n" onclick="vote(-1)">假轨迹 Delete / N</button><button onclick="go(at+1)">下一条 ↓</button><button onclick="undo()">撤销 ⌘Z</button></footer>
<div id="mask" hidden><div id="modal"></div></div>
<script>
const $=s=>document.getElementById(s),call=(...q)=>window.webkit.messageHandlers.meteor.postMessage(JSON.stringify(q))
let all=[],items=[],at=0,historyList=[],full=false,images=[],folders=[],dest='',total=0,errors=0,waiting=false
let video=false,stores=[],timer=0,box=null
function stopPlay(){clearTimeout(timer);$('ring').hidden=true;box=null}
function switchTo(v){
 if(v===video||waiting)return
 stopPlay()
 stores[+video]={all,items,at,historyList,full,folders,dest,total,errors,m:$('mode').selectedIndex}
 video=v;call('mode',v)
 let z=stores[+v]||{all:[],items:[],at:0,historyList:[],full:v,folders:[],dest:'',total:0,errors:0,m:1}
 ;({all,items,at,historyList,full,folders,dest,total,errors}=z)
 $('ph').className=v?'':'y';$('vi').className=v?'y':''
 $('prefs').hidden=!v;$('mode').selectedIndex=z.m;$('mode').options[0].disabled=v
 $('mode').options[2].text=v?'灵敏检测':'深度找回'
 $('mode').options[3].text=v?'含干扰轨迹':'全部线索'
 $('out').textContent=dest?'更改输出位置':'选择输出位置';$('out').title=dest
 $('view').textContent=v?(full?'隐藏定位圈':'显示定位圈'):'查看全图'
 pathChanged('source',folders);go(at)
 if(!all.length)$('blank').textContent=v?'选择视频或文件夹，建议使用 MP4 或 MOV':'选择照片文件夹，优先读取 JPG'
}
function endWait(){waiting=false;$('mask').hidden=true}
function positionRing(){
 let p=$('photo'),e=$('ring');if(!video||!full||!box||!p.naturalWidth){e.hidden=true;return}
 let [x,y,w,h]=box,s=Math.min(p.width/p.naturalWidth,p.height/p.naturalHeight)
 e.hidden=false;e.style.left=p.width/2+(x+w/2-p.naturalWidth/2)*s+'px';e.style.top=p.height/2+(y+h/2-p.naturalHeight/2)*s+'px'
 e.style.width=e.style.height=Math.max(35,Math.hypot(w,h)*s+20)+'px'
}
$('photo').onload=positionRing;window.onresize=positionRing
function playClip(i,frames,b){
 if(!video||items[at]?.[0]!==i||!frames.length)return
 stopPlay();box=b;let n=0;$('blank').textContent='';$('photo').hidden=false
 function draw(){let f=frames[n];$('photo').src='data:image/jpeg;base64,'+f[1];n=(n+1)%frames.length;timer=setTimeout(draw,n?Math.min(300,Math.max(15,1000*(frames[n][0]-f[0]))):280)}
 draw()
}
function clearFolders(){if(folders.length)modal('清空目录和本次复检记录？原片和已导出文件保留。',[['取消',()=>{}],['清空目录',()=>call('clear')]])}
function pathChanged(k,p){if(k=='source'){
 folders=p;$('src').textContent=video?'选择视频/文件夹'+(p.length?' · '+p.length:''):p.length?'添加照片文件夹 · '+p.length:'选择照片文件夹'
 let el=$('folders');el.textContent=p.map((v,i)=>(i+1)+'　'+v).join('\n');el.scrollTop=el.scrollHeight
 $('note').textContent=p.length?'已选 '+p.length+' 项素材，可继续追加。开始检测后更新候选。':'请选择照片文件夹'
 }else{dest=p[0];$('out').textContent='更改输出位置';$('out').title=dest;$('note').textContent=dest}}
function modal(t,buttons){$('mask').hidden=false;let m=$('modal');m.textContent='';let label=document.createElement('div');label.textContent=t;m.append(label);for(let [s,f] of buttons){let b=document.createElement('button');b.textContent=s;b.onclick=()=>{$('mask').hidden=true;f()};m.append(b)}}
function notice(s){modal(s,[['知道了',()=>{}]])}
function run(){if(!folders.length)return notice('请先选择照片文件夹');if(all.some(x=>x[3]))modal('重新检测会清空当前判定，是否继续？',[['取消',()=>{}],['重新检测',start]]);else start()}
function start(){stopPlay();waiting=true;$('mask').hidden=false;$('modal').innerHTML='<b id="stat">正在读取素材…</b><br><progress id="prog"></progress><br><button onclick="call(&quot;pause&quot;);this.textContent=this.textContent==&quot;暂停&quot;?&quot;继续&quot;:&quot;暂停&quot;">暂停</button> <button onclick="call(&quot;stop&quot;);this.disabled=true">停止</button>';call('scan',$('mode').selectedIndex)}
function progress(i,n){if(!waiting)return;$('stat').textContent='检测中　'+i+' / '+n;if(n){$('prog').max=n;$('prog').value=i}}
function results(r,n,e){waiting=false;$('mask').hidden=true;all=r.sort((a,b)=>a[4].split(' · ')[0].localeCompare(b[4].split(' · ')[0],undefined,{numeric:true}));total=n;errors=e;historyList=[];filterRows()}
function filterRows(){items=all.filter(x=>x[2]<=$('mode').selectedIndex);go(0)}
function go(i){stopPlay();at=Math.min(Math.max(i,0),Math.max(0,items.length-1));let r=items[at],el=$('list');el.textContent='';$('photo').hidden=true;images=[];$('blank').textContent=r?'正在读取…':'当前档位没有候选';$('who').textContent=r?r[4]+'　'+(at+1)+' / '+items.length+(r[5]?'　暗线补检':r[6]?'　疑似飞机':''):'暂无轨迹'
$('note').textContent=total+(video?' 个视频　':' 张素材　')+errors+' 张读取失败　'+items.filter(x=>!x[3]).length+' 条待判定　'+new Set(items.filter(x=>x[3]==1).map(x=>x[0])).size+(video?' 段已保留':' 张已保留')
for(let j=Math.max(0,at-65);j<Math.min(items.length,at+66);j++){let x=items[j],b=document.createElement('button');b.textContent=(j+1)+'  '+x[4];let s=document.createElement('b');s.textContent=x[3]==1?'✓':x[3]?'×':'·';b.append(s);b.onclick=()=>go(j);el.append(b);if(at==j)b.className='on'}
if(r){el.querySelector('.on').scrollIntoView({block:'center'});call('preview',r[0],r[1])}}
function show(i,j,a,b){if(video)return;let r=items[at];if(!r||r[0]!=i||r[1]!=j)return;images=[a,b];render()}
function render(){let s=images[+full];$('blank').textContent=s?'':'无法显示预览';$('photo').hidden=!s;if(s)$('photo').src='data:image/jpeg;base64,'+s;$('view').textContent=full?'查看局部':'查看全图'}
function swap(){full=!full;if(video){positionRing();$('view').textContent=full?'隐藏定位圈':'显示定位圈'}else render()}
function light(){let p=$('photo');p.style.filter=p.style.filter?'':'brightness(2.5)'}
function put(r,v){r[3]=v;call('vote',r[0],r[1],v)}
function vote(v){let r=items[at];if(!r)return;historyList.push([r,r[3]]);put(r,v);go(at+1)}
function undo(){let h=historyList.pop();if(!h)return;put(...h);if(!items.includes(h[0])){$('mode').selectedIndex=h[0][2];items=all.filter(x=>x[2]<=h[0][2])}go(items.indexOf(h[0]))}
function finish(){if(!dest)return notice('请选择输出位置');let m=$('mode').selectedIndex,yes=new Set(items.filter(r=>r[3]==1).map(r=>r[0])),pending=items.filter(r=>!r[3]&&!yes.has(r[0]));let exp=p=>{modal(video?'正在导出 MOV 片段…':'正在复制到新建结果文件夹…',[]);call('export',m,p,Math.max(0,+$('pre').value),Math.max(0,+$('post').value),$('merge').checked)}
if(pending.length)modal('还有 '+new Set(pending.map(r=>r[0])).size+' 项未判定。全部排除仅跳过待判素材，原片保持不变。',[['跳转检查',()=>go(items.indexOf(pending[0]))],['全部保留',()=>exp(1)],['全部排除',()=>exp(0)],['取消',()=>{}]]);else exp(0)}
document.onkeydown=e=>{if(!$('mask').hidden||['INPUT','SELECT'].includes(e.target.tagName))return;let k=e.key.toLowerCase();if((e.metaKey||e.ctrlKey)&&k=='z')undo();else if(k=='arrowup')go(at-1);else if(k=='arrowdown'||k==' ')go(at+1);else if(k=='y'||k=='enter')vote(1);else if(['backspace','delete','n'].includes(k))vote(-1);else return;e.preventDefault()}
</script></html>)ML"
