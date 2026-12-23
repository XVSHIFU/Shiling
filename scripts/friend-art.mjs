// Package the supplied dsh-pet v0.4.14 animations as small indexed PNG sprite sheets.
// FFmpeg reads the author's actual VP9 alpha frames. The game loop never decodes video.
// Art attribution and terms are in docs/伙伴素材许可.txt.
import fs from "node:fs";
import path from "node:path";
import {spawnSync} from "node:child_process";
import {createHash} from "node:crypto";
import {deflateSync,crc32} from "node:zlib";
import assert from "node:assert/strict";
const cache="build/friend", output=cache+"/sprites";
const width=288,height=162,rate=12,columns=10;
const digest="a7f11e57288decbeb8dd82b70c4bfb8a1b40736b20e04d0650191b8e024178d0";
const version="3:"+digest;
const src=process.argv[2]||"tmp/bridge/assets.asar";
const file=cache+"/frames.json";
const hash=b=>createHash("sha256").update(b).digest("hex");
const primary=[
 ["idle","待机呼吸休闲","发会儿呆"],["wave","点击回应-元气挥手","挥挥手"],["walk","开心小跑","小跑"],
 ["sleep","睡觉-循环","睡个好觉"],["doze","睡觉-开始","躺好"],["wake","睡觉-起来","起床"],
 ["carry","被鼠标拖拽悬空反馈","被拎起来"],["giggle","点击回应-挠痒咯咯笑","挠痒痒"],
 ["happy","点击回应-开心跃动","蹦一下"],["look","东张西望","东张西望"],["stretch","超大伸懒腰","伸懒腰"],
 ["cat","撸猫","撸猫"],["dance","轻快摇摆舞","跳支舞"],["music","小提琴演奏","拉小提琴"],
 ["fish","鲸鱼吐泡泡特效","吹泡泡"],["play","原地专心玩魔方","玩魔方"],["whale","蓝鲸现世","蓝鲸现身"],
 ["code","写代码","敲代码"],["think","工作状态-思考冒泡","想一想"],["cheer","工作状态-雀跃庆祝","庆祝"],
 ["note","轻快记录","记笔记"],["say","碎碎念-对屏碎碎念","说句话"],["yawn","哈欠连天","打哈欠"],
 ["snack","大口吃零食","吃零食"],["gift","拆礼物","拆礼物"],["spin","小幅度原地360度旋转展示","转一圈"],
 ["snow","堆雪人","堆雪人"],["kite","放风筝","放风筝"],["melon","吃西瓜","吃西瓜"],["autumn","被落叶淹没","扑进落叶"],
 ["moon","中秋赏月吃月饼","吃月饼"],["run","侧身急躁跑","快步跑"],["jump","被吓一跳","吓一跳"],
 ["dumpling","吃粽子","吃粽子"],["light","放孔明灯","放天灯"],["swing","荡秋千","荡秋千"],
 ["rice","吃白饭","吃白饭"],["shy","点击回应-害羞惊讶","害羞"],["soup","吃汤圆","吃汤圆"],
 ["lion","舞狮头","舞狮"],["christmas","装点圣诞树","装扮圣诞树"],["balloon","吹气球","吹气球"]
];
const category=(s,i)=>{
 if(i<10)return "日常";
 if(/余额/.test(s))return "表情";
 if(/春节|年糕|饺子|茱萸|月饼|重阳|粽子|汤圆|腊八|灯|福字|红包|南瓜|舞狮|河灯|圣诞|烟花|穿针|青团|长寿面|雪人|风筝|纳凉|落叶|礼物|小幽灵/.test(s))return "节令";
 if(/吃|饭|火锅|早餐/.test(s))return "进食";
 if(/代码|工作状态|记录|碎碎念/.test(s))return "工作";
 if(/舞|演奏|笛子|魔术|哼歌|神奇|礼仪|三球|变鸽|换装|现世|凭空|环绕/.test(s))return "表演";
 if(/哈欠|睡|牙|照镜|懒腰|小憩|小跑|伸懒|旋转|发呆|轻松|张望/.test(s))return "日常";
 if(/撞|点击|吓|回应/.test(s))return "表情";
 return "玩耍";
};
function chunk(type,data){
  const encoded=Buffer.concat([Buffer.from(type),data]);
  const head=Buffer.alloc(4),foot=Buffer.alloc(4);
  head.writeUInt32BE(data.length);foot.writeUInt32BE(crc32(encoded));
  return Buffer.concat([head,encoded,foot]);
}
// Build one palette per clip in premultiplied colour space. Preserve partially
// transparent hair, bows and outlines on both very light and very dark hosts.
function palette(rgba,bits){
  const colors=new Map();
  for(let i=0;i<rgba.length;i+=4){
    const a=rgba[i+3];if(a<16)continue;
    const code=(a>>4)<<15|(rgba[i]>>3)<<10|(rgba[i+1]>>3)<<5|(rgba[i+2]>>3);
    const t=colors.get(code);
    if(t){t.count++;t.r+=rgba[i];t.g+=rgba[i+1];t.b+=rgba[i+2];t.alpha+=a;}
    else colors.set(code,{code,count:1,r:rgba[i],g:rgba[i+1],b:rgba[i+2],alpha:a});
  }
  const vector=Array.from(colors.values());
  for(const t of vector){
    const m=t.alpha/t.count/255;
    t.v=[t.r*m/t.count,t.g*m/t.count,t.b*m/t.count,255*m];
    t.weight=Math.pow(t.count,.63);
  }
  const vec=t=>t.v;
  function score(part){
    let sum=0;const center=[0,0,0,0],varSum=[0,0,0,0];
    for(const a of part){sum+=a.weight; for(let i=0;i<4;i++){center[i]+=a.v[i]*a.weight;varSum[i]+=a.v[i]*a.v[i]*a.weight;}}
    const variance=varSum.map((v,k)=>(v-center[k]*center[k]/sum)*[1,1.15,1,2][k]);
    const best=part.length<2?-1:Math.max(...variance);
    return {part,center:center.map(v=>v/sum),score:best,channel:variance.indexOf(best)};
  }
  const sets=[score(vector)];
  while(sets.length<255){
    sets.sort((a,b)=>b.score-a.score);
    const {part,center,channel,score:best}=sets.shift();
    if(best<=0){sets.push(score(part));break;}
    const less=[],more=[];for(const t of part)(t.v[channel]<center[channel]?less:more).push(t);
    if(!less.length||!more.length){sets.push(score(part));break;}
    sets.push(score(less),score(more));
  }
  const table=Buffer.alloc(3*(sets.length+1)),alpha=Buffer.alloc(sets.length+1);
  for(let j=1;j<=sets.length;j++){
    const v=sets[j-1].center;
    for(let k=0;k<3;k++)table[j*3+k]=Math.min(255,Math.round(v[k]*255/v[3]));
    alpha[j]=Math.round(v[3]);
  }
  for(const t of vector){
    let best=Infinity,idx=0;
    for(let j=0;j<sets.length;j++){
      const v=sets[j].center,q=t.v;
      const err=(v[0]-q[0])**2+(v[1]-q[1])**2+(v[2]-q[2])**2+2*(v[3]-q[3])**2;
      if(err<best){best=err;idx=j+1;}
    }
    bits[t.code]=idx;
  }
  return [table,alpha];
}
function bake(bytes,dest){
  const run=spawnSync("ffmpeg",["-nostdin","-v","error","-threads","2","-c:v","libvpx-vp9","-i","pipe:0",
    "-vf","fps="+rate+",scale="+width+":"+height+":flags=lanczos,format=rgba","-an","-threads","1","-f","rawvideo","pipe:1"],
    {input:bytes,maxBuffer:132*1024**2,windowsHide:true});
  assert.equal(run.status,0,"ffmpeg "+(run.error||run.stderr));
  let rgba=run.stdout;
  const count=rgba.length/(width*height*4);
  assert(Number.isInteger(count)&&count>1&&count<=600);
  let l=width,r=0,t=height,b=0;
  for(let i=3;i<rgba.length;i+=4)if(rgba[i]>15){
    const x=(i>>2)%width,y=Math.floor((i>>2)/width)%height;
    l=Math.min(l,x);t=Math.min(t,y);r=Math.max(r,x);b=Math.max(b,y);
  }
  // All clips keep the same local 16:9 anchor. Two transparent pixels prevent
  // neighbouring tiles from bleeding into one another at fractional DPI.
  const w=r-l+5,h=b-t+5,rows=Math.ceil(count/columns),pitch=columns*w+1;
  const pixels=Buffer.alloc(rows*h*pitch),lut=Buffer.alloc(1<<19);
  const [rgb,alpha]=palette(rgba,lut);
  for(let n=0;n<count;n++){
    const at=(Math.floor(n/columns)*h+2)*pitch+n%columns*w+3;
    for(let y=t;y<=b;y++){
      let a=4*((n*height+y)*width+l),o=at+(y-t)*pitch;
      for(let x=l;x<=r;x++,a+=4,o++)if(rgba[a+3]>=16)
        pixels[o]=lut[(rgba[a+3]>>4)<<15|(rgba[a]>>3)<<10|(rgba[a+1]>>3)<<5|(rgba[a+2]>>3)];
    }
  }
  const info=Buffer.alloc(13);info.writeUInt32BE(pitch-1);info.writeUInt32BE(rows*h,4);info[8]=8;info[9]=3;
  const png=Buffer.concat([Buffer.from([137,80,78,71,13,10,26,10]),chunk("IHDR",info),
    chunk("PLTE",rgb),chunk("tRNS",alpha),chunk("IDAT",deflateSync(pixels,{level:7})),chunk("IEND",Buffer.alloc(0))]);
  fs.writeFileSync(dest,png);
  return {w,h,x:l-2,y:t-2,count,bytes:png.length,sha:hash(png)};
}
fs.mkdirSync(output,{recursive:true});
let data=fs.existsSync(file)?JSON.parse(fs.readFileSync(file,"utf8")):{};
const whole=data.version===version&&data.frames?.length===115&&data.frames.every(e=>{
 const dest=output+"/"+e.key+".png";
 return fs.existsSync(dest)&&hash(fs.readFileSync(dest))===e.sha;
});
if(!whole){
  if(!fs.existsSync(src))throw Error("需要作者发布的 dsh-pet v0.4.14 Windows 原包，见 README。");
  const packed=fs.readFileSync(src);
  assert.equal(hash(packed),digest,"Use the original v0.4.14 asset bundle.");
  const tree=JSON.parse(packed.toString("utf8",16,16+packed.readUInt32LE(12)));
  const items=tree.files.assets.files.webm.files,offset=8+packed.readUInt32LE(4);
  const names=Object.keys(items).map(s=>s.replace(/\.webm$/,""));
  assert.equal(names.length,115);
  const list=primary.slice();
  for(const [i,n] of names.entries())if(!primary.some(m=>m[1]===n))list.push(["act"+i,n,n.replace(/^(点击回应|工作状态|余额|碰撞回应|碎碎念)-/,"")]);
  assert.equal(list.length,115);
  data={version,width,height,columns,rate,frames:[]};
  for(const [i,[key,orig,label]] of list.entries()){
    const input=items[orig+".webm"];assert(input,orig);
    const start=offset+Number(input.offset),dst=output+"/"+key+".png";
    const f=bake(packed.subarray(start,start+input.size),dst);
    data.frames.push({key,orig,label,group:category(orig,i),...f});
    if(i<4||i%10===0)console.log(i,key,f.bytes,f.count);
  }
  fs.writeFileSync(file,JSON.stringify(data));
}
const d=JSON.parse(JSON.stringify(data,(k,v)=>["bytes","sha","orig","version"].includes(k)?undefined:v));
const lines=d.frames.map(f=>'{L"'+f.key+'",L"'+f.label+'",L"'+f.group+'",'+[f.w,f.h,f.x,f.y,f.count].join(",")+'},');
fs.writeFileSync("build/catalog/companion.h",["// Generated in scripts/friend-art.mjs",
 'constexpr int clipWidth='+width+',clipHeight='+height+',animationRate='+rate+',clipColumns='+columns+';',
 'constexpr Sprite sprites[]={',...lines,'};'].join("\n"));
fs.writeFileSync("build/catalog/companion.json",JSON.stringify(d));
console.log("Companion",d.frames.length,"actions,",data.frames.reduce((v,f)=>v+f.bytes,0),"bytes");
