const assert=require('node:assert'),elements={},calls=[]
const el=()=>({style:{},append(){},querySelector(){return {scrollIntoView(){}}},options:[{},{},{},{}],selectedIndex:1})
const document={getElementById:id=>elements[id]??=el(),createElement:el},window={webkit:{messageHandlers:{meteor:{postMessage:s=>calls.push(JSON.parse(s))}}}}
eval(require('node:fs').readFileSync('ui.js','utf8')+`
pathChanged('source',['photo']);results([[0,0,1,0,'A.jpg',false,false]],1,0);vote(1)
switchTo(true);assert(video);pathChanged('source',['C0021.mp4']);results([[0,0,1,0,'C0021.mp4',false,false]],1,0);vote(-1)
switchTo(false);assert.equal(items[0][3],1);undo();assert.equal(items[0][3],0);switchTo(true);assert.equal(items[0][3],-1);undo();assert.equal(items[0][3],0);console.log('mode and vote tests passed')`)
