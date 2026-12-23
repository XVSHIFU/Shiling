const fs = require("node:fs"), assert=require("node:assert/strict");
const bytes=fs.readFileSync(process.argv[2]||"tmp/scene.wasm");
const catalog=JSON.parse(fs.readFileSync("build/catalog/catalog.json","utf8"));
let api=new WebAssembly.Instance(new WebAssembly.Module(bytes),{env:{sinf:Math.sin,sqrtf:Math.sqrt}}).exports;
if(process.argv[3]){
    require("node:vm").runInThisContext(fs.readFileSync(process.argv[3],"utf8"));
    api=globalThis.ShilingScene();
}
let total=0,peak=0;
function render(i,w,h,t,d=1,a=1,flags=3){
    const n=api.sh_scene(i,w,h,Math.min(22,h/2),t,d,a,w/2,0,flags,0xffffffff);
    assert.ok(n>0&&n<65536,'command count '+n+' for '+i);
    peak=Math.max(n,peak);
    const data=new Float32Array(api.memory.buffer,api.sh_data(),n);
    let ptr=0;
    while(ptr<n){
        const [op,num,ink,alpha,width]=data.subarray(ptr,ptr+5);
        assert(op<=4&&op>=0&&num>=2&&num<=800&&ink>=0&&ink<=0xffffff&&alpha>0&&alpha<=1&&width>=0);
        ptr+=5;
        for(let j=0;j<num;j++){
            const x=data[ptr++],y=data[ptr++];
            assert(Number.isFinite(x)&&Number.isFinite(y));
            if(j===1&&op>=2)continue;
            assert(y<h+((flags&4)?17:4), 'out of bounds '+i+' '+y);
            if(h>42&&w>360&&x>w*.32&&x<w*.68)assert(y<17||y>=h, 'intrudes into text: '+i+' '+JSON.stringify([x,y]));
        }
    }
    assert.equal(ptr,n);
    total++;
    return Buffer.from(data.buffer.slice(data.byteOffset,data.byteOffset+data.byteLength));
}
for(const theme of catalog.themes){
    api.sh_reset();
    const pair=render(theme.i,740,96,3.2);
    assert.deepEqual(pair,render(theme.i,740,96,3.2));
    assert(!pair.equals(render(theme.i,740,96,3.2,1,.55)),"strength must change "+theme.key);
    assert(!pair.equals(render(theme.i,740,96,3.2,.4,1)),"density must change "+theme.key);
    assert(!pair.equals(render(theme.i,740,96,4.0)));
    for(let t=0;t<8;t++){
        api.sh_touch(70+t*7,t*.413,.95);
        for(const [w,h] of [[175,54],[370,82],[725,98],[1600,174],[3900,240]])
            render(theme.i,w,h,t*.413+t*.07,1.8,1.63);
    }
}
// Both backends must use the same local habitat state and leave the editor clear.
for(const {i} of catalog.themes){
    api.sh_reset();
    for(const [w,h] of [[265,48],[518,60],[740,104],[1200,192]])for(const t of [0,9.24,10.32,11.06,12.51,13.74,74.87]){
        api.sh_life(t,0,-1,0,0,0);
        render(i,w,h,t,1.6,1,7);
        render(i,w,h,t,1,1,7|8|32);
    }
}
for(let i=29;i<=40;i++){
    api.sh_reset();
    const edge=(time,flags)=>{
        api.sh_life(time,0,-1,0,0,0);
        return render(i,716,80,8.15,1,1,flags);
    };
    const idle=edge(0,5);
    assert([9.59,10.23,11.3].some(t=>!idle.equals(edge(t,5))), 'missing festive rim '+i);
    assert(edge(0,5|64).equals(edge(10.23,5|64)),'moving decorations in still mode '+i);
    if(i!==35)assert(edge(0,4).equals(edge(10.23,4)),'edge switch ignored '+i);
}
for(const i of [1,25,27,35]){
    api.sh_reset();
    function frame(clock,flags=7){
        api.sh_life(clock,0,-1,0,0,0);
        return render(i,736,98,9,1,1,flags);
    }
    assert(!frame(1).equals(frame(10.89)),'episode missing '+i);
    assert(!frame(1).equals(frame(1,7|8)),'visitor switch missing '+i);
    assert(!frame(1,6).equals(frame(1,6|8)),'visitors require edges '+i);
    assert(frame(0,7|64).equals(frame(11.1,7|64)),'story in still mode '+i);
}
for(let seed=0;seed<3;seed++)for(let prop=0;prop<4;prop++)for(let rev=0;rev<=1;rev++){
    api.sh_reset();
    for(const [w,h] of [[226,42],[408,52],[600,105],[1270,185]]){
        const draw=(age,fed=-1,night=0)=>{
            api.sh_life(1,age,fed,seed,prop,rev);
            return render(17,w,h,4,1,1,7|16|night);
        };
        const frames=[0,.51,6.01,24.01].map(age=>draw(age));
        assert.equal(new Set(frames.map(a=>a.toString('hex'))).size,4,'growth '+[seed,prop,rev,w]);
        assert(!draw(24.01,1.7).equals(frames[3]));
        assert(draw(24.01,6).equals(frames[3]));
        assert(!draw(24.01,-1,32).equals(frames[3]));
    }
}
for (const [year,days] of Object.entries(catalog.dates)){
   assert.equal(days.length,36);
   const sorted=days.slice(22,24).concat(days.slice(0,22));
   assert(sorted.every((d,i)=>d>=(Math.floor(i/2)+1)*100+1 && d<(Math.floor(i/2)+1)*100+32 && (!i||d>sorted[i-1])),year);
}
console.log(total+" valid motion frames, largest command list "+peak+" / 65536");
