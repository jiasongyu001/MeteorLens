const assert=require('node:assert'),elements={},calls=[]
const el=()=>({style:{},append(){},querySelector(){return {scrollIntoView(){}}},options:[{},{},{},{}],selectedIndex:1,value:2})
const document={getElementById:id=>elements[id]??=el(),createElement:el},window={webkit:{messageHandlers:{meteor:{postMessage:s=>calls.push(JSON.parse(s))}}}}
for(const mode of ['Photo','Video']){
eval(require('node:fs').readFileSync('mac'+mode+'/ui.js','utf8')+`
assert.equal(video,mode==='Video');pathChanged('source',['source']);pathChanged('dest',['out']);results([[0,0,1,0,'candidate',false,false]],1,0);vote(1);assert.equal(items[0][3],1);undo();assert.equal(items[0][3],0);vote(1);finish();assert.equal(calls.at(-1)[0],'export');assert.equal(calls.at(-1).length,video?6:3);console.log(mode,'passed')`)}
