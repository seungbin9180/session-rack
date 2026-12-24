// Silk-screened artwork as transparent PNGs, one per scene, on the full canvas.  node ink.js <outdir>
const {chromium}=require('playwright'),fs=require('fs'),path=require('path');
const L=JSON.parse(fs.readFileSync(path.join(__dirname,'layout.json'))),F=path.join(__dirname,'../Fonts'),out=process.argv[2];
const T=(x,y,s,t,c,o='')=>`<text x="${x}" y="${y}" font-size="${s}" fill="${c}" text-anchor="middle" ${o}>${t}</text>`;
const ticks=(k,c,big)=>{let s='';const r=k.d/2+7;for(let i=0;i<=20;i++){if(i%2&&!big)continue;const a=(-135+13.5*i)*Math.PI/180,l=i%10==0?8:i%2?3:5.5;s+=`<line x1="${k.x+Math.sin(a)*r}" y1="${k.y-Math.cos(a)*r}" x2="${k.x+Math.sin(a)*(r+l)}" y2="${k.y-Math.cos(a)*(r+l)}" stroke="${c}" stroke-width="${i%10==0?2.2:1.4}"/>`}return s};
const inks={};
const panelInk=['#e8ecef','#f0e2c8','#17110a','#17110a','#efe6d2','#ece7db','#d9dde2','#e4e6ea'];
L.amps.forEach((a,i)=>{const c=panelInk[i],y=a[4];let s='';L.KX.forEach((x,j)=>{s+=ticks({x,y,d:62},c,false)+T(x,y+53,14.5,L.AK[j][1],c,'letter-spacing="1"')});
 s+=T(292,y+53,13,'INPUT',c,'letter-spacing="1"')+T(1046,y+53,13,'STANDBY',c,'letter-spacing=".6"')+T(1106,y+53,13,'POWER',c,'letter-spacing="1"');inks['amp'+i]=s});
{let s='';const pc=['#eef3f8','#17181a','#f3efe0'];for(const k of L.knobs.filter(k=>k.page=='pedal')){const c=pc[k.x<520?0:k.x<860?1:2];s+=ticks(k,c,k.d>80)+T(k.x,k.y+k.d/2+(k.d>80?28:24),14,k.label,c,'letter-spacing="1"')}
 L.pedals.forEach((p,i)=>{s+=`<text x="${p[1]}" y="540" text-anchor="middle" font-size="46" fill="${pc[i]}" style="font-family:Y">${p[2]}</text>`+T(p[1],568,14,p[3],pc[i],'letter-spacing="5"')});inks.pedal=s}
{let s='';const dark={silver:'#14161a'},col=u=>dark[u[5]]||'#e9e6dd';for(const k of L.knobs.filter(k=>k.page=='rack')){const u=L.units.find(u=>k.y>u[1]&&k.y<u[1]+u[2]),c=col(u);s+=ticks(k,c,k.d>70)+T(k.x,k.y+k.d/2+31,k.d>70?18:16,k.label,c,'letter-spacing="1"')}
 for(const b of L.buttons.filter(b=>b.page=='rack')){const u=L.units.find(u=>b.y>u[1]&&b.y<u[1]+u[2]);s+=b.value<0&&/On$/.test(b.id)?`<text x="${b.x+30}" y="${b.y+6}" font-size="17" fill="${col(u)}" letter-spacing="1.5">${b.label}</text>`:T(b.x,b.y+34,15,b.label,col(u),'letter-spacing="1"')}
 for(const u of L.units)s+=`<text x="604" y="${u[1]+48}" font-size="25" style="font-family:BB" letter-spacing="3" fill="${col(u)}">${u[3]}</text><text x="1284" y="${u[1]+46}" text-anchor="end" font-size="13" letter-spacing="3" fill="${col(u)}">${u[4]}</text><line x1="604" x2="1284" y1="${u[1]+57}" y2="${u[1]+57}" stroke="${col(u)}" opacity=".6"/>`;inks.rack=s}
const ff=(n,f)=>`@font-face{font-family:${n};src:url(data:font/ttf;base64,${fs.readFileSync(F+'/'+f,'base64')})}`;
(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:L.W,height:L.H},deviceScaleFactor:3});
for(const [n,s] of Object.entries(inks)){await p.setContent(`<style>${ff('B','BarlowCondensed-SemiBold.ttf')}${ff('BB','BarlowCondensed-Bold.ttf')}${ff('Y','Yellowtail-Regular.ttf')}body{margin:0;background:transparent}text{font-family:B}</style><svg width="${L.W}" height="${L.H}" style="display:block">${s}</svg>`);await p.evaluate(()=>document.fonts.ready);await p.waitForTimeout(150);await p.screenshot({path:`${out}/ink_${n}.png`,omitBackground:true})}await b.close()})();
