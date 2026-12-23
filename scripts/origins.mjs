import fs from "node:fs";
import {crc32} from "node:zlib";
// The prints and mark are programmatic originals. Record their source in each
// generated copy, including icons used by Windows and by the unpacked extension.
const dir="build/catalog/";
const ico=fs.readFileSync(dir+"Shiling.ico");
const count=ico.readUInt16LE(4);
const head=ico.subarray(0,6+16*count);
const marks=[];let offset=head.length;
const origin=s=>Buffer.from("Description\0Original Shiling artwork generated locally by scripts/"+s,"ascii");
for(let i=0;i<count;i++){
  const at=6+16*i,size=head[at]||256,file=dir+"mark"+size+".png";
  const pixels=fs.readFileSync(file);
  const data=origin("Brand.cs. Sun over a snowy peak and an S-shaped stream, "+size+"px.");
  const chunk=Buffer.alloc(data.length+12);chunk.writeUInt32BE(data.length);chunk.write("tEXt",4);data.copy(chunk,8);
  chunk.writeUInt32BE(crc32(chunk.subarray(4,-4)),chunk.length-4);
  const png=Buffer.concat([pixels.subarray(0,-12),chunk,pixels.subarray(-12)]);
  fs.writeFileSync(file,png);
  head.writeUInt32LE(png.length,at+8);head.writeUInt32LE(offset,at+12);
  marks.push(png);offset+=png.length;
}
fs.writeFileSync(dir+"Shiling.ico",Buffer.concat([head,...marks]));
for(let i=0;i<10;i++){
  const season=i>=8?"mid-autumn":["spring","summer","autumn","winter"][i%4];
  const file=dir+"view"+i+".jpg",pixels=fs.readFileSync(file);
  const credit=origin("Landscapes.cs. Procedural lakeside scroll, "+season+(i<4||i===8?" daylight.":" by moonlight."));
  const tag=Buffer.from([255,254,0,0]);tag.writeUInt16BE(credit.length+2,2);
  fs.writeFileSync(file,Buffer.concat([pixels.subarray(0,2),tag,credit,pixels.subarray(2)]));
}
