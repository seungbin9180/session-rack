// Silk-screened artwork as transparent PNGs, one per scene, on the full canvas.  node ink.js <outdir>
const {chromium}=require('playwright'),fs=require('fs'),path=require('path');
const L=JSON.parse(fs.readFileSync(path.join(__dirname,'layout.json'))),F=path.join(__dirname,'../Fonts'),out=process.argv[2];
const T=(x,y,s,t,c,o='')=>`<text x="${x}" y="${y}" font-size="${s}" fill="${c}" text-anchor="middle" ${o}>${t}</text>`;
const ticks=(k,c,big)=>{let s='';const r=k.d/2+7;for(let i=0;i<=20;i++){if(i%2&&!big)continue;const a=(-135+13.5*i)*Math.PI/180,l=i%10==0?8:i%2?3:5.5;s+=`<line x1="${k.x+Math.sin(a)*r}" y1="${k.y-Math.cos(a)*r}" x2="${k.x+Math.sin(a)*(r+l)}" y2="${k.y-Math.cos(a)*(r+l)}" stroke="${c}" stroke-width="${i%10==0?2.2:1.4}"/>`}return s};
const inks={};
const panelInk=['#e8ecef','#f0e2c8','#17110a','#17110a','#efe6d2','#ece7db','#d9dde2','#e4e6ea'];
L.amps.forEach((a,i)=>{const c=panelInk[i],y=a[4];let s='';L.KX.forEach((x,j)=>{s+=ticks({x,y,d:62},c,false)+T(x,y+53,14.5,L.AK[j][1],c,'letter-spacing="1"')});
 s+=T(292,y+53,13,'INPUT',c,'letter-spacing="1"')+T(1046,y+53,13,'STANDBY',c,'letter-spacing=".6"')+T(1106,y+53,13,'POWER',c,'letter-spacing="1"');inks['amp'+i]=s});
const VB={};
for(const d of L.devices){let s='';if(!d.rack){const c='#'+d.style[1],X=557,Y=277;for(const q of d.knobs){const k={...q,x:q.x+X,y:q.y+Y};s+=ticks(k,c,k.d>80)+T(k.x,k.y+k.d/2+(k.d>80?28:24),14,k.label,c,'letter-spacing="1"')}
 const f=d.style[2],z=f=='Y'?46:d.name.length>9?36:44;s+=`<text x="700" y="540" text-anchor="middle" font-size="${z}" fill="${c}" ${f=='BB'?'letter-spacing="2"':''} style="font-family:${f}">${d.name}</text>`+T(700,568,14,d.sub,c,`letter-spacing="${d.sub.length>12?3:5}"`)}
 else{const c={silver:'#14161a',cream:'#2a1c10',grey:'#eef0f2'}[d.style[0]]||'#e9e6dd',Y=395;for(const q of d.knobs){const k={...q,y:q.y+Y};s+=ticks(k,c,k.d>70)+T(k.x,k.y+k.d/2+31,k.d>70?18:16,k.label,c,'letter-spacing="1"')}
 d.buttons.forEach((b,i)=>{s+=i==0?`<text x="${b.x+30}" y="${b.y+Y+6}" font-size="17" fill="${c}" letter-spacing="1.5">${b.label}</text>`:T(b.x,b.y+Y+34,15,b.label,c,'letter-spacing="1"')});
 s+=`<text x="604" y="${Y+48}" font-size="25" style="font-family:BB" letter-spacing="3" fill="${c}">${d.name}</text><text x="1284" y="${Y+46}" text-anchor="end" font-size="13" letter-spacing="3" fill="${c}">${d.sub}</text><line x1="604" x2="1284" y1="${Y+57}" y2="${Y+57}" stroke="${c}" opacity=".6"/>`}
 inks[(d.rack?'rack_':'pedal_')+d.key]=s}
const ff=(n,f)=>`@font-face{font-family:${n};src:url(data:font/ttf;base64,${fs.readFileSync(F+'/'+f,'base64')})}`;
(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:L.W,height:L.H},deviceScaleFactor:3});
for(const [n,s] of Object.entries(inks)){await p.setContent(`<style>${ff('B','BarlowCondensed-SemiBold.ttf')}${ff('BB','BarlowCondensed-Bold.ttf')}${ff('Y','Yellowtail-Regular.ttf')}body{margin:0;background:transparent}text{font-family:B}</style><svg width="${L.W}" height="${L.H}" style="display:block">${s}</svg>`);await p.evaluate(()=>document.fonts.ready);await p.waitForTimeout(150);await p.screenshot({path:`${out}/ink_${n}.png`,omitBackground:true})}await b.close()})();
