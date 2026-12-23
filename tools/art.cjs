// Original layered vector artwork. Run with Node and sharp to regenerate PNG sprites.
const sharp = require('sharp'), fs = require('fs')
process.chdir(__dirname+'/..')
const metal='url(#gold)', dark='#07252b', inner='#113c40'
let defs=`<defs>
<linearGradient id="gold" x2="0" y2="1"><stop stop-color="#fff4b2"/><stop offset=".24" stop-color="#e6b36a"/><stop offset=".54" stop-color="#ac622f"/><stop offset=".81" stop-color="#f3b957"/><stop offset="1" stop-color="#733719"/></linearGradient>
<linearGradient id="tube"><stop stop-color="#482b23"/><stop offset=".18" stop-color="#ba6841"/><stop offset=".37" stop-color="#ffdb80"/><stop offset=".47" stop-color="#edab55"/><stop offset=".68" stop-color="#a65a25"/><stop offset=".89" stop-color="#703316"/><stop offset="1" stop-color="#edac55"/></linearGradient>
<linearGradient id="enamel" x2=".15" y2="1"><stop stop-color="#41827a"/><stop offset=".28" stop-color="#205a55"/><stop offset=".7" stop-color="#103833"/><stop offset="1" stop-color="#071e23"/></linearGradient>
<linearGradient id="mint" x2="0" y2="1"><stop stop-color="#d0ffcc"/><stop offset=".48" stop-color="#7fe5af"/><stop offset="1" stop-color="#30b498"/></linearGradient>
<radialGradient id="shade"><stop stop-color="#166164"/><stop offset="1" stop-color="#06282f"/></radialGradient>
<radialGradient id="glow"><stop stop-color="white"/><stop offset=".28" stop-color="white" stop-opacity=".55"/><stop offset="1" stop-color="white" stop-opacity="0"/></radialGradient></defs>`
const palette=[['#a5ffff','#00d5ff','#1061c6'],['#fff3a8','#ffc530','#d07000'],['#ffd5a7','#ff6747','#b30e35'],['#e0cbff','#b387ff','#6035c2']]
palette.forEach(([a,b,c],i)=>defs+=`<defs><radialGradient id="gem${i}" cx=".35" cy=".28" r=".78"><stop stop-color="${a}"/><stop offset=".38" stop-color="${b}"/><stop offset=".8" stop-color="${c}"/><stop offset="1" stop-color="${b}"/></radialGradient></defs>`)
const rect=(x,y,w,h,r,f,s="none",sw=1)=>`<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${r}" fill="${f}" stroke="${s}" stroke-width="${sw}"/>`
const dot=(x,y,r,f,s="none",sw=1)=>`<circle cx="${x}" cy="${y}" r="${r}" fill="${f}" stroke="${s}" stroke-width="${sw}"/>`
const path=(d,f,s="none",sw=1)=>`<path d="${d}" fill="${f}" stroke="${s}" stroke-width="${sw}"/>`
const g=(trans,body)=>`<g transform="${trans}">${body}</g>`
const each=(n,fn)=>Array.from({length:n},(_,i)=>fn(i)).join('')
const gl=(x,y,r)=>dot(x,y,r,'url(#glow)')
function pic(name,w,h,body,scale=3,out='Resources/'+name+'.png',flat=false){
 let svg=`<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${w} ${h}" width="${Math.round(w*scale)}" height="${Math.round(h*scale)}" stroke-linecap="round" stroke-linejoin="round">${defs}${body}</svg>`
 let img=sharp(Buffer.from(svg)); if(flat)img=img.flatten({background:dark});return img.png().toFile(out)
}
const screw=(x,y,r=2.6)=>dot(x,y,r,metal,'#402918',.75)+path(`M${x-r*.4} ${y+r*.4}l${r*.8} -${r*.8}`,'none','#704426',.7)
const drop=(x,y,r,i)=>g(`translate(${x} ${y}) scale(${r/20})`,path('M0 -29 C-2 -20 -20 -6 -20 6 A20 20 0 0 0 20 6 C20 -6 2 -20 0 -29Z',`url(#gem${i})`,palette[i][0],1.4)+path('M-12 6 Q-13 1 -5 -9','none','white',3.8)+dot(-10,13,1.6,'white')+path('M1 21 Q12 20 15 9','none',palette[i][0],1.8))
const gear=(x,y,r,n)=>g(`translate(${x} ${y}) scale(${r/50})`,each(n,i=>g('rotate('+i*360/n+')',rect(-5,-50,10,10,1.4,metal,'#663c20',.8)))+dot(0,0,44,metal,'#563122',1)+dot(0,0,38,'url(#shade)','#492c1b',2)+dot(0,0,34,'none','#cb9451',.8)+each(n*2,i=>g('rotate('+i*180/n+')',path('M0 -31v'+(i%2?2:4),'none','#ffdf88',1))))
const logo=gear(80,80,75,18)+drop(80,80,29,0)+path('M35 83 Q35 115 70 124 M125 83 Q125 115 90 124','none','#8be1ae',1.6)+each(2,i=>g(i?'translate(160 0) scale(-1 1)':'',each(4,j=>g('rotate('+(-j*15)+' 80 80)',path('M36 93 Q26 89 27 78 Q36 83 36 93 M37 94 Q36 84 45 79 Q45 89 37 94','#a9de86')))))
pic('emblem',160,160,logo,4)
for (const [out,size] of [['android/app/src/main/res/drawable/appicon.png',192],['ios/Dewcraft/Images.xcassets/AppIcon.appiconset/icon.png',1024]])pic('',160,160,rect(0,0,160,160,0,'url(#shade)')+logo,size/160,out,true)
fs.writeFileSync('ios/Dewcraft/Images.xcassets/AppIcon.appiconset/Contents.json',JSON.stringify({images:[{filename:'icon.png',idiom:'universal',platform:'ios',size:'1024x1024'}],info:{author:'xcode',version:1}}))
fs.writeFileSync('ios/Dewcraft/Images.xcassets/Contents.json',JSON.stringify({info:{author:'xcode',version:1}}))
pic('light',64,64,gl(32,32,32),2)
pic('star',36,36,path('M18 2L23 12L34 14L26 22L28 33L18 28L8 33L10 22L2 14L13 12Z',metal,'#ffe698',1.5))
pic('spark',20,20,path('M10 0Q11 9 20 10Q11 11 10 20Q9 11 0 10Q9 9 10 0','white'))
for(let i=0;i<3;i++){
 let [a,b,c]=palette[i], gem='url(#gem'+i+')'
 pic('ball'+i,16,16,dot(8,8,6.5,gem,a,1)+dot(6,5,1.9,'white')+path('M9 13Q12 12 13 9','none',a,1))
 pic('drop'+i,32,40,drop(16,21,13,i))
 pic('tap'+i,78,76,
  gear(39,28,26,12)+rect(29,25,20,36,3,'url(#tube)',dark,2)+rect(24,47,30,7,3,metal,dark,1.4)+rect(26,56,26,9,3,metal,dark,1.5)+rect(30,62,18,4,2,b,dark,1)+dot(39,28,18,metal,dark,1.2)+dot(39,28,15,inner,'#663819',2)+drop(39,28,8,i)+screw(18,28)+screw(60,28))
 let bulb='M17 11L17 19 C-1 36 14 61 40 61 C66 61 81 36 63 19L63 11Z'
 pic('jar'+i,80,72,path(bulb,'#062433',dark,3)+path(bulb,'#153c46',a,1.2)+rect(14,6,52,8,3,metal,dark,2)+rect(18,6,44,3,1,b)+rect(18,56,44,9,4,metal,dark,2)+rect(23,64,34,4,2,inner,metal,1.6)+path('M18 34Q18 28 23 23 M61 42Q62 38 62 34','none','#9cd2d3',2.8)+screw(18,11)+screw(62,11))
 pic('fill'+i,56,42,path('M9 0Q29 4 47 0 C66 21 51 41 28 41 C5 41 -10 21 9 0',gem)+path('M9 1Q29 5 47 1','none',a,2))
}
function panel(name,w,h,r,green=false){
 pic(name,w,h,rect(2,4,w-4,h-5,r,'#031c21')+rect(2,2,w-4,h-6,r,green?'url(#mint)':'url(#enamel)',green?'#bfffd8':metal,2)+rect(5,5,w-10,h-12,Math.max(1,r-3),'none',green?'#48b492':'#376760',1))
}
panel('round',48,50,22); panel('primary',218,60,25,true);panel('action',164,52,20);panel('modal',344,416,25);panel('tool',72,76,16);panel('card',340,76,18);panel('cell',61,66,16);panel('tooltip',320,36,15)
const icons={
 pause:'M9 7v14 M19 7v14',play:'M8 5L22 14L8 23Z',reset:'M6 10a9 9 0 1 1 -1 7M5 4v7h7',back:'M18 5L9 14L18 23',next:'M10 5L19 14L10 23',
 home:'M4 13L14 4L24 13M7 11v12h5v-7h4v7h5V11',undo:'M11 5L4 12L11 19 M4 12H16Q24 12 24 23',
 sound:'M4 11H8L14 6V22L8 17H4Z M18 11Q21 14 18 17M21 7Q28 14 21 21',mute:'M4 11H8L14 6V22L8 17H4Z M19 11l6 6M19 17l6 -6',
 hint:'M11 18Q11 16 8 13A7.5 7.5 0 1 1 20 13Q17 16 17 18Z M11 22h6 M13 25h2',trash:'M5 8H23 M11 5h6M8 9L9 23H19L20 9M12 12v7M16 12v7',
 close:'M7 7L21 21M7 21L21 7',tick:'M4 14L11 21L24 7',plus:'M6 14H22M14 6V22',minus:'M6 14H22',pencil:'M4 24L6 17L19 4L24 9L11 22Z M16 7L21 12',
 levels:'M5 5H12V12H5Z M17 5H24V12H17Z M5 17H12V24H5Z M17 17H24V24H17Z',rotate:'M5 13A9 9 0 0 1 22 10M22 5v6H16 M23 15A9 9 0 0 1 6 18M6 23V17H12',
 info:'M14 13V21 M14 7V8',lock:'M7 12H21V23H7ZM10 12V9A4 4 0 1 1 18 9V12'}
for(const [name,d] of Object.entries(icons)) pic('i_'+name,28,28,path(d,['play','levels'].includes(name)?'#fff1c6':'none','#fff1c6',2.5),4)
pic('handle',36,36,dot(18,18,16,'url(#mint)',dark,2)+path('M10 17A8 8 0 0 1 25 14 M25 9V15H19 M26 19A8 8 0 0 1 11 22 M11 27V21H17','none',dark,2.1))
pic('ring',128,128,'<circle cx="64" cy="64" r="55" stroke="#c7ffda" stroke-width="1.2" stroke-dasharray="4 5" fill="none"/>'+each(12,i=>g('rotate('+i*30+' 64 64)',dot(64,9,1.8,'#bafed7'))))
pic('part0',84,34,path('M8 8L15 26Q42 34 69 26L76 8Z','url(#enamel)',dark,2.5)+each(6,i=>path('M'+(14+i*9)+' 12l5 13l5 -13','none','#e0984e',1.8))+rect(12,23,60,5,2,metal,dark,1.2)+rect(4,5,76,10,5,metal,dark,2)+rect(9,5,66,5,2,'url(#mint)',dark,.9)+screw(9,11)+screw(75,11))
pic('part1',96,24,rect(2,5,92,14,6,metal,dark,2)+rect(8,7,80,9,4,'#2d5152',dark,1)+each(5,i=>path('M'+(22+i*12)+' 9l4 3l-4 3','none','#9fecc8',1.8))+screw(8,12)+screw(88,12))
pic('part2',72,48,path('M9 4L52 12L62 36L9 44Q21 24 9 4','url(#enamel)',metal,2.5)+rect(23,12,37,24,5,'url(#gold)',dark,2)+rect(28,15,30,18,4,'#3a265c')+each(3,i=>path('M'+(31+i*8)+' 19l5 5l-5 5','none','#e3bbff',2.3))+rect(55,9,9,30,3,metal,dark,1.7)+rect(64,15,4,18,2,'#e6a9ff',dark,1)+screw(20,24))
pic('part3',76,38,rect(3,6,70,26,8,'url(#gold)',dark,2)+rect(6,8,64,20,6,'#f3bc51','#ffe28b',1.5)+each(11,j=>dot(12+5*j,14+9*(j%2),j%3+1.3,'#a65d26','#fce28b',.8))+rect(33,25,10,10,3,'url(#tube)',dark,1))
pic('wall',100,24,rect(1,2,98,20,4,'url(#enamel)',dark,2)+rect(5,5,90,14,3,'#314948','#56746c',1)+each(8,i=>path('M'+(16+9*i)+' 7l-5 10','none','#213b3c',3))+screw(8,12,3.5)+screw(92,12,3.5))

pic('white',4,4,rect(0,0,4,4,0,'white'))
