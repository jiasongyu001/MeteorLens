from pathlib import Path as P
s=P('../../v133/mac/page.inc').read_text(encoding='utf8')
s=s.replace('<strong>星迹 <small>METEORLENS</small></strong>','''<button id="ph" class="y" onclick="switchTo(false)">照片模式</button><button id="vi" onclick="switchTo(true)">视频模式</button>''').replace('选择素材文件夹','选择照片文件夹').replace('导出保留照片','导出已保留').replace('<button onclick="go(at+1)">跳过 空格</button>','').replace('确认 Enter','是流星 Enter').replace('假轨迹 ⌫','假轨迹 Delete')
s=s.replace('<button onclick="swap()"','''<span hidden id="prefs">前 <input type="number" id="pre" min="0" max="600" value="2"> 秒　后 <input type="number" id="post" min="0" max="600" value="2"> 秒　<label><input type="checkbox" id="merge" checked> 合并重叠</label></span><button onclick="swap()"''')
s=s.replace('</style>','''input[type=number]{width:48px;background:#263548;color:white;border:1px solid #455672;border-radius:5px;padding:5px}#ring{border:1.5px solid white;position:absolute;border-radius:50%;pointer-events:none;transform:translate(-50%,-50%)}.canvas{overflow:hidden}#mask{z-index:4}.bar{gap:6px}#who{max-width:360px;text-overflow:ellipsis;overflow:hidden;white-space:nowrap}</style>''').replace('<img id="photo" hidden>','<img id="photo" hidden><div id="ring" hidden></div>')
s=s.replace('function clearFolders()',r'''let video=false,stores=[],timer=0,box=null
function stopPlay(){clearTimeout(timer);$('ring').hidden=true;box=null}
function switchTo(v){
 if(v===video||waiting)return
 stopPlay()
 stores[+video]={all,items,at,historyList,full,folders,dest,total,errors,m:$('mode').selectedIndex}
 video=v;call('mode',v)
 let z=stores[+v]||{all:[],items:[],at:0,historyList:[],full:false,folders:[],dest:'',total:0,errors:0,m:1}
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
function clearFolders()''')
s=s.replace("full:false,folders","full:v,folders")
s=s.replace("p.length?'添加素材文件夹 · '+p.length:'选择照片文件夹'","video?'选择视频/文件夹'+(p.length?' · '+p.length:''):p.length?'添加照片文件夹 · '+p.length:'选择照片文件夹'").replace(' 个文件夹，可继续追加',' 项素材，可继续追加')
s=s.replace("function start(){waiting", "function start(){stopPlay();waiting").replace("call('scan')","call('scan',$('mode').selectedIndex)").replace("function go(i){at","function go(i){stopPlay();at")
s=s.replace("function swap(){full=!full;render()}","function swap(){full=!full;if(video){positionRing();$('view').textContent=full?'隐藏定位圈':'显示定位圈'}else render()}")
s=s.replace("function show(i,j,a,b){let","function show(i,j,a,b){if(video)return;let")
s=s.replace("total+' 张素材　'","total+(video?' 个视频　':' 张素材　')").replace(".size+' 张已保留'",".size+(video?' 段已保留':' 张已保留')")
s=s.replace("modal('正在复制到新建结果文件夹…',[]);call('export',m,p)","modal(video?'正在导出 MOV 片段…':'正在复制到新建结果文件夹…',[]);call('export',m,p,Math.max(0,+$('pre').value),Math.max(0,+$('post').value),$('merge').checked)").replace(".size+' 张照片未判定。全部删除仅排除未判定照片，不删除原片。'",".size+' 项未判定。全部排除仅跳过待判素材，原片保持不变。'").replace('全部删除','全部排除')
s=s.replace("e.target.tagName=='SELECT'","['INPUT','SELECT'].includes(e.target.tagName)").replace("if(!folders.length)return notice('请先选择素材文件夹')","if(!folders.length)return notice('请先选择素材')")
s=s.replace("if(r){el.querySelector","if(r){el.querySelector").replace("all=r;total=n","all=r.sort((a,b)=>a[4].split(' · ')[0].localeCompare(b[4].split(' · ')[0],undefined,{numeric:true}));total=n")
P('page.inc').write_text(s,encoding='utf8')
P('ui.js').write_text(s.split('<script>')[1].split('</script>')[0],encoding='utf8')
