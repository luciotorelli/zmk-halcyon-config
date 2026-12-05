const {createCanvas}=require('@napi-rs/canvas');const fs=require('fs');
const document={createElement:()=>createCanvas(1,1)};
const code=fs.readFileSync('design.js','utf8').replace('function mk(c){c.width=W;c.height=H;','function mk(c){c.width=W;c.height=H;');
eval(code+`
function bits(c){const g=c.getContext('2d');const d=g.getImageData(0,0,c.width,c.height).data;let r=[];for(let y=0;y<c.height;y++){let row='';for(let x=0;x<c.width;x++)row+=d[(y*c.width+x)*4]<128?'1':'0';r.push(row)}return r}
const frames=states.map(s=>{const c=createCanvas(88,184);draw(c,s);return bits(c)});
let c=createCanvas(88,184);let o=mk(c);o.R(0,0,88,184,'#000');parrot(o,48,94,1.25,'#fff','#000',true);o.th();const pf=bits(c);
const arcs=[true,false].map(l=>{const c=createCanvas(88,184);const o=mk(c);signal(o,{link:l},32,'arcs');o.R(36,0,52,184,'#fff');o.th();return bits(c)});
fs.writeFileSync('assets.json',JSON.stringify({frames,pf,arcs}));
`);
