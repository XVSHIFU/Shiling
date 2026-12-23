// The offline sampler uses the same painter as the browser extension.
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
const base=path.resolve(path.dirname(fileURLToPath(import.meta.url)),"..");
const app=path.resolve(base,process.argv[2]||"build/desktop/preview/网页扩展");
const script=["catalog.js","shared.js","common.js","paint.js"]
  .map(name=>{
    const data=fs.readFileSync(path.join(app,name),"utf8");
    // The sampler never loads the optional companion or its sprite catalogue.
    return name==="catalog.js"?data.split("\nglobalThis.ShilingPet=")[0]:data;
  }).join("\n;\n").replace(/<\/script/gi,"<\\/script");
const pic=(name,type="jpeg")=>"data:image/"+type+";base64,"+fs.readFileSync(path.join(app,name)).toString("base64");
const values={
  source:script,
  views:JSON.stringify(Array.from({length:10},(_,i)=>pic("view"+i+".jpg"))),
  mark:pic("mark128.png","png")
};
const credits=[["Shiling","LICENSE"],["lunar-javascript","node_modules/lunar-javascript/LICENSE"],["Binaryen","node_modules/binaryen/LICENSE"]]
  .map(([name,file])=>name+"\n"+fs.readFileSync(path.join(base,file),"utf8")).join("\n\n").replace(/<\/script/gi,"<\\/script");
const html=fs.readFileSync(path.join(base,"docs","showcase.html"),"utf8")
  .replace(/\[\[(source|views|mark)\]\]/g,(_,key)=>values[key])
  .replace("</body>",()=>'<script type="text/plain" id="licenses">\n'+credits+'\n</script>\n</body>');
const output=path.join(base,"artifacts","时令-窗沿小剧场.html");
fs.mkdirSync(path.dirname(output),{recursive:true});
fs.writeFileSync(output,html);
console.log(output);
