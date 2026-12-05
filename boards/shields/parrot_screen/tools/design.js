
const MODE="badge";
let W=88,H=184;
const states=[{n:1,name:"BASE",bat:82,link:true},{n:2,name:"LOWER",bat:82,link:true},{n:3,name:"RAISE",bat:41,link:true},{n:4,name:"BOTH",bat:12,link:false}];
const F={"0":"01110100011001110101110011000101110","1":"00100011000010000100001000010001110","2":"01110100010000100010001000100011111","3":"11111000100010000010000011000101110","4":"00010001100101010010111110001000010","%":"11000110010001000100010001001100011","A":"01110100011000111111100011000110001","B":"11110100011000111110100011000111110","E":"11111100001000011110100001000011111","H":"10001100011000111111100011000110001","I":"01110001000010000100001000010001110","K":"10001100101010011000101001001010001","L":"10000100001000010000100001000011111","N":"10001110011010110011100011000110001","O":"01110100011000110001100011000101110","R":"11110100011000111110101001001010001","S":"01111100001000001110000010000111110","T":"11111001000010000100001000010000100","W":"10001100011000110101101011010101010","5":"11111100001111000001000011000101110","6":"00110010001000011110100011000101110","7":"11111000010001000100010000100001000","8":"01110100011000101110100011000101110","9":"01110100011000101111000010001001100"," ":"00000000000000000000000000000000000"};
function mk(c){c.width=W;c.height=H;const g=c.getContext("2d");g.imageSmoothingEnabled=false;
 const o={g,ink:"#000",paper:"#fff",
  R(x,y,w,h,col){g.fillStyle=col||o.ink;g.fillRect(Math.round(x),Math.round(y),Math.round(w),Math.round(h))},
  box(x,y,w,h,t=1,col){o.R(x,y,w,t,col);o.R(x,y+h-t,w,t,col);o.R(x,y,t,h,col);o.R(x+w-t,y,t,h,col)},
  glyph(ch,x,y,s,col,dot){const b=F[ch]||F[" "];for(let r=0;r<7;r++)for(let k=0;k<5;k++)if(b[r*5+k]==="1"){ if(dot){g.fillStyle=col||o.ink;g.beginPath();g.arc(x+k*s+s/2,y+r*s+s/2,s*0.42,0,7);g.fill()} else o.R(x+k*s,y+r*s,s,s,col)}},
  str(t,x,y,s,col,align="left",gap=1){const w=t.length*(5*s+gap*s)-gap*s;let sx=align==="center"?x-w/2:align==="right"?x-w:x;for(const ch of t){o.glyph(ch,sx,y,s,col);sx+=5*s+gap*s}return w},
  th(){const d=g.getImageData(0,0,W,H);for(let i=0;i<d.data.length;i+=4){const v=d.data[i]<128?0:255;d.data[i]=d.data[i+1]=d.data[i+2]=v;d.data[i+3]=255}g.putImageData(d,0,0)}};
 o.R(0,0,W,H,"#fff");return o}
// parrot in a 30x52 box, fg body, bg details
function parrot(o,x,y,s,fg,bg,flip){const g=o.g;g.save();g.translate(x,y);if(flip){g.translate(30*s,0);g.scale(-1,1)}g.scale(s,s);
 g.fillStyle=fg;g.beginPath();g.moveTo(10,30);g.lineTo(18,31);g.lineTo(13,52);g.lineTo(9,51);g.closePath();g.fill();
 g.beginPath();g.ellipse(14.5,24,8,12.5,-0.25,0,7);g.fill();
 g.beginPath();g.arc(17,10,7.2,0,7);g.fill();
 g.beginPath();g.moveTo(14,4);g.lineTo(11,-1);g.lineTo(15,2.5);g.lineTo(15,-2);g.lineTo(17.5,3);g.fill();
 g.fillStyle=bg;g.strokeStyle=fg;g.lineWidth=1.1;g.beginPath();g.moveTo(22.5,6);g.quadraticCurveTo(29.5,7,27.5,15.5);g.lineTo(25.8,13.2);g.quadraticCurveTo(24.5,12,22.8,13);g.closePath();g.fill();g.stroke();
 g.fillStyle=bg;g.beginPath();g.arc(18.2,8.8,2.4,0,7);g.fill();g.fillStyle=fg;g.beginPath();g.arc(18.8,8.8,1.1,0,7);g.fill();
 g.strokeStyle=bg;g.lineWidth=1.2;g.beginPath();g.moveTo(9.5,17);g.quadraticCurveTo(8,27,13,35);g.stroke();
 g.beginPath();g.moveTo(10.5,24);g.lineTo(14,23);g.moveTo(11,28);g.lineTo(15,27.5);g.stroke();
 g.strokeStyle=fg;g.lineWidth=1.4;g.beginPath();g.moveTo(13,35);g.lineTo(12,39);g.moveTo(17,35);g.lineTo(17,39);g.stroke();
 g.restore()}
function battery(o,s,style){
 if(style==="pill"){o.R(4,6,80,22);o.R(6,8,76,18,"#fff");const f=Math.round(72*s.bat/100);o.R(8,10,f,14);
   const t=s.bat+"%";const tw=t.length*6*2-2;const tx=44-tw/2;o.R(tx-3,9,tw+6,16,"#fff");o.str(t,44,10,2,null,"center");return}
 if(style==="cells"){const n=Math.ceil(s.bat/20);for(let i=0;i<5;i++){const x=4+i*10;i<n?o.R(x,9,8,16):o.box(x,9,8,16,1)}o.R(54,13,2,8);o.str(s.bat+"%",86,11,2,null,"right",0.5);return}
 if(style==="dots"){const n=Math.round(s.bat/10);for(let i=0;i<10;i++){const g=o.g;g.fillStyle="#000";g.beginPath();g.arc(8+i*8,12,i<n?3.2:1.2,0,7);g.fill()}o.str(s.bat+"%",44,19,1,null,"center");return}
 o.box(4,8,44,20,2);o.R(48,13,3,10);o.R(8,12,Math.round(36*s.bat/100),12);o.str(s.bat+"%",86,11,2,null,"right",0.5)}
function signal(o,s,y,style){
 if(style==="arcs"){const g=o.g;g.strokeStyle="#000";g.lineWidth=3;for(let i=1;i<=3;i++){g.beginPath();g.arc(16,y+20,i*6,-Math.PI*0.78,-Math.PI*0.22);s.link?g.stroke():(g.setLineDash([2,3]),g.stroke(),g.setLineDash([]))}g.fillStyle="#000";g.beginPath();g.arc(16,y+19,2.5,0,7);g.fill();
   o.str(s.link?"LINK":"LOST",86,y+6,2,null,"right",0.5);if(!s.link){g.lineWidth=2;g.beginPath();g.moveTo(4,y+2);g.lineTo(28,y+22);g.stroke()}return}
 [5,9,13,17].forEach((h,i)=>{const x=6+i*7;s.link?o.R(x,y+18-h,5,h):o.box(x,y+18-h,5,h)});o.str(s.link?"LINK":"LOST",86,y+5,2,null,"right",0.5);
 if(!s.link){o.g.strokeStyle="#000";o.g.lineWidth=2;o.g.beginPath();o.g.moveTo(4,y);o.g.lineTo(34,y+20);o.g.stroke()}}
function draw(c,s){const o=mk(c);const g=o.g;
 if(MODE==="dots"){battery(o,s,"dots");signal(o,s,32,"bars");for(let x=4;x<84;x+=4)o.R(x,60,2,2);
   o.glyph(String(s.n),44-27.5,72,11,null,true);o.str(s.name,44,154,1,null,"center",1)}
 if(MODE==="perch"){battery(o,s,"bat");signal(o,s,34,"bars");
   o.R(0,147,88,3);o.R(6,150,2,3);o.R(22,144,6,2);o.R(26,142,3,2);
   parrot(o,1,96,1,"#000","#fff");o.glyph(String(s.n),40,66,9);o.str(s.name,62,136,1,null,"center",1)}
 if(MODE==="badge"){battery(o,s,"cells");signal(o,s,32,"arcs");o.R(0,62,88,122);
   o.glyph(String(s.n),8,84,9,"#fff");parrot(o,48,94,1.25,"#fff","#000",true);o.str(s.name,26,158,1,"#fff","center",1);o.R(4,170,80,1,"#fff")}
 if(MODE==="shadow"){battery(o,s,"pill");signal(o,s,34,"arcs");
   const x=44-27.5,y=68,sc=11;const b=F[String(s.n)];for(let r=0;r<7;r++)for(let k=0;k<5;k++)if(b[r*5+k]==="1"){for(let yy=0;yy<sc;yy++)for(let xx=0;xx<sc;xx++)if((xx+yy)%2===0)o.R(x+k*sc+xx+4,y+r*sc+yy+4,1,1)}
   o.glyph(String(s.n),x,y,sc);o.g.fillStyle="#000";}
 if(MODE==="ring"){battery(o,s,"pill");signal(o,s,32,"bars");const cx=44,cy=110;g.strokeStyle="#000";g.lineWidth=6;g.beginPath();g.arc(cx,cy,37,0,7);g.stroke();
   for(let i=0;i<4;i++){const a=-Math.PI/2+i*Math.PI/2;const on=i===s.n-1;g.fillStyle=on?"#000":"#fff";g.beginPath();g.arc(cx+Math.cos(a)*37,cy+Math.sin(a)*37,on?7:4.5,0,7);g.fill();if(!on){g.strokeStyle="#000";g.lineWidth=2;g.stroke();g.lineWidth=6}}
   o.glyph(String(s.n),cx-17.5,cy-24.5,7);o.str(s.name,44,156,1,null,"center",1)}
 if(MODE==="duo"){battery(o,s,"cells");signal(o,s,32,"bars");
   const parrots=[[0,0],[0,0]];o.R(0,60,88,2);
   parrot(o,4,66,0.62,"#000","#fff");parrot(o,62,66,0.62,"#000","#fff",true);o.glyph(String(s.n),44-20,70,8);o.str(s.name,44,134,2,null,"center",0.5)}
 o.th()}
