import fs from "node:fs";
import path from "node:path";
const [dest,version]=process.argv.slice(2);
fs.mkdirSync(dest,{recursive:true});
const into=(name)=>path.join(dest,name);
const manifest=JSON.parse(fs.readFileSync("web/manifest.json","utf8"));
if(version&&version!=="dev"){manifest.version=version;delete manifest.version_name;}
fs.writeFileSync(into("manifest.json"),JSON.stringify(manifest,null,2)+"\n");
for(const name of ["popup.html","popup.css","native.html"])fs.copyFileSync("web/"+name,into(name));
for(const name of ["worker","popup","common","paint","content","buddy","native"])fs.copyFileSync("build/web/"+name+".js",into(name+".js"));
for(const name of ["catalog.js",...[16,32,48,128].map(n=>"mark"+n+".png"),...Array.from({length:10},(_,i)=>"view"+i+".jpg")])
  fs.copyFileSync("build/catalog/"+name,into(name));
// Ahead-of-time compilation leaves no dynamic code creation in the extension.
fs.appendFileSync(into("catalog.js"),"\nglobalThis.ShilingPet="+fs.readFileSync("build/catalog/companion.json","utf8")+";\n");
fs.cpSync("build/friend/sprites",into("sprites"),{recursive:true});
fs.copyFileSync("docs/伙伴素材许可.txt",into("credits.txt"));
const emitted=fs.readFileSync("tmp/engine.mjs","utf8");
const code=emitted.replace(/^import \* as env from 'env';/,"const env={sinf:Math.sin,sqrtf:Math.sqrt,expf:Math.exp};")
  .replace(/^export var (memory|sh_data|sh_reset|sh_touch|sh_scene|sh_life|sh_grab|sh_pull|sh_drop|sh_step|sh_pose) = retasmFunc\.\w+;$/gm,"");
if(!code.includes("var retasmFunc = asmFunc(")||/^\s*(import|export) /m.test(code))throw Error("Unexpected wasm2js exports");
fs.writeFileSync(into("shared.js"),"globalThis.ShilingScene=function(){\n"+code+"\nreturn retasmFunc;\n};\n");
console.log("Extension built at "+dest);
