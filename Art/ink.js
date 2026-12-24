// Draws the silk-screened panel artwork (transparent PNG) from layout.json.
const {chromium}=require('playwright'),fs=require('fs'),path=require('path');
const L=JSON.parse(fs.readFileSync(path.join(__dirname,'layout.json'))),F=path.join(__dirname,'../Fonts');
const dark={gold:'#1a140a',silver:'#14161a'};
const col=u=>dark[L.units.find(x=>x[0]==u)[5]]||'#e9e6dd';
const T=(x,y,s,t,c,o='')=>`<text x="${x}" y="${y}" font-size="${s}" fill="${c}" text-anchor="middle" ${o}>${t}</text>`;
let s='';
for(const k of L.knobs){const c=col(k.unit),r=k.d/2+7,big=k.d>70;
 for(let i=0;i<=20;i++){if(i%2&&!big)continue;const a=(-135+13.5*i)*Math.PI/180,l=i%10==0?8:i%2?3:5.5;
  s+=`<line x1="${k.x+Math.sin(a)*r}" y1="${k.y-Math.cos(a)*r}" x2="${k.x+Math.sin(a)*(r+l)}" y2="${k.y-Math.cos(a)*(r+l)}" stroke="${c}" stroke-width="${i%10==0?2:1.3}"/>`;
  if(big&&i%10==0)s+=T(k.x+Math.sin(a)*(r+17),k.y-Math.cos(a)*(r+17)+4,13,i/2,c);}
 s+=T(k.x,k.y+(big?70:48),big?17:14.5,k.label,c,'letter-spacing="1"');}
for(const b of L.buttons){const c=col(b.unit);
 s+=b.side=='right'?`<text x="${b.x+30}" y="${b.y+5.5}" font-size="16" fill="${c}" letter-spacing=".8">${b.label}</text>`:T(b.x,b.y+(b.unit=='pre'||b.unit=='cab'?32:48),14.5,b.label,c,'letter-spacing="1"');}
for(const [u,x] of L.lines){const y=L.units.find(a=>a[0]==u)[1];s+=`<line x1="${x}" x2="${x}" y1="${y+18}" y2="${y+102}" stroke="${col(u)}" stroke-width="1" opacity=".45"/>`}
const u=Object.fromEntries(L.units.map(a=>[a[0],a]));
s+=`<text x="560" y="${u.pre[1]+46}" style="font-family:Y" font-size="35" fill="${col('pre')}">Session Tube</text><text x="752" y="${u.pre[1]+44}" font-size="13" letter-spacing="2.6" fill="${col('pre')}">${u.pre[4]}</text>`;
s+=`<line x1="752" x2="1290" y1="${u.pre[1]+52}" y2="${u.pre[1]+52}" stroke="${col('pre')}" stroke-width="1.5"/>`;
// unit names on the left ear, vertical
for(const a of L.units){if(a[0]=='pre')continue;const cy=a[1]+a[2]/2;s+=`<text transform="translate(${a[2]>150?96:98},${cy}) rotate(-90)" text-anchor="middle" font-size="${a[2]>150?15:11.5}" style="font-family:BB" letter-spacing="${a[2]>150?2.4:1.1}" fill="${col(a[0])}">${a[3]}</text>`}
const html=`<style>@font-face{font-family:B;src:url(data:font/ttf;base64,${fs.readFileSync(F+'/BarlowCondensed-SemiBold.ttf','base64')})}@font-face{font-family:BB;src:url(data:font/ttf;base64,${fs.readFileSync(F+'/BarlowCondensed-Bold.ttf','base64')})}@font-face{font-family:Y;src:url(data:font/ttf;base64,${fs.readFileSync(F+'/Yellowtail-Regular.ttf','base64')})}body{margin:0;background:transparent}text{font-family:B}</style><svg width="${L.W}" height="${L.H}" style="display:block">${s}</svg>`;
(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:L.W,height:L.H},deviceScaleFactor:3});await p.setContent(html);await p.evaluate(()=>document.fonts.ready);await p.waitForTimeout(300);await p.screenshot({path:process.argv[2],omitBackground:true});await b.close()})();
