// Optional artwork build. See README for setup. Each icon uses a 100-unit square.
const { Resvg } = require('@resvg/resvg-js')
const { writeFileSync } = require('node:fs')
const path = require('node:path')
const save = (name, data) => writeFileSync(path.join(__dirname, '../Assets', name), data)
const ink = '#152c4a', white = '#fffefa', gold = '#ffce37', red = '#ff605b'
const pathData = (d, fill='none', width=6, stroke=ink) =>
  `<path d="${d}" fill="${fill}" stroke="${stroke}" stroke-width="${width}"/>`
const rect = (x,y,w,h,r,fill,width=0,stroke=ink) =>
  `<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${r}" fill="${fill}" stroke="${stroke}" stroke-width="${width}"/>`
const circle = (x,y,r,fill,width=0,stroke=ink) =>
  `<circle cx="${x}" cy="${y}" r="${r}" fill="${fill}" stroke="${stroke}" stroke-width="${width}"/>`
const group = (transform, body) => `<g transform="${transform}">${body}</g>`
const star = (x,y,s,fill=gold,stroke=ink) => group(`translate(${x},${y}) scale(${s})`,
  pathData('M0 -39 L12 -13 40 -9 20 11 24 38 0 25 -24 38 -20 11 -40 -9 -12 -13Z',fill,5,stroke))
const sparkle = pathData('M50 0 Q54 44 100 50 Q54 54 50 100 Q45 56 0 50 Q45 45 50 0','#fff',0)
const coin = circle(50,53,43,'#e58116',7) + circle(50,46,42,gold,6) +
  circle(50,46,30,'#ffac10',4,'#d57813') + pathData('M21 35 Q27 16 52 14','none',6,white) +
  star(50,46,.52,'#fff799','#e58613')
const dice = []
for (let n=1;n<=6;++n) {
  let body = rect(5,10,90,86,19,'#bcc9d1',5)+rect(5,4,90,85,18,white,5)+
      pathData('M13 29 Q12 13 30 12 H67','none',6,'#fff')
  const points = []
  if (n % 2) points.push([50,46])
  if (n>=2) points.push([29,25],[71,67])
  if (n>=4) points.push([29,67],[71,25])
  if (n===6) points.push([29,46],[71,46])
  for (const [x,y] of points)
    body += circle(x,y-1,n===1?15:8.5,'#c5c9c6')+circle(x,y+1,n===1?14:8,n===1||n===4?'#ee5143':ink)
  dice.push(body)
}
const ball = circle(50,43,34,'#9863eb',6)+
  pathData('M20 46 Q48 35 61 52 Q70 58 80 42 Q76 76 50 75 Q24 73 20 46','#7043be',0) +
  pathData('M28 36 Q30 24 44 20','none',7,white)+group('translate(34,23) scale(.44)',sparkle) +
  pathData('M27 73 H73 L83 89 Q84 93 78 93 H22 Q16 93 17 89Z',gold,6) +
  star(84,17,.31,'#ffe34c')+star(12,61,.26,white)
const chance = group('rotate(10 50 50)',
  pathData('M21 29 C22 -1 81 -8 83 25 Q85 44 62 54 Q57 57 57 65 H35 Q33 47 48 39 Q69 27 54 23 Q46 21 43 34Z','#ffbe18',6) +
  circle(45,83,12,gold,6)+pathData('M33 20 Q40 12 52 12','none',5,white))
const ticket = group('rotate(-18 50 50)',
  pathData('M7 20 H93 V39 Q75 50 93 61 V80 H7 V61 Q25 50 7 39Z','#ff7897',6)+
  pathData('M65 25V31M65 43V51M65 63V71','none',5,ink)+star(40,49,.53,'#fff19d'))
const car = rect(21,58,15,31,6,ink)+rect(64,58,15,31,6,ink) +
  pathData('M13 57 L23 43 31 20 Q33 15 40 15 H61 Q68 15 69 20 L77 43 87 57 V76 H13Z','#0fb7ab',6) +
  pathData('M24 43 L32 20 Q33 17 40 17 H61 Q68 17 69 20 L76 43Z','#d7f9ff',5)+
  circle(29,60,7,white)+circle(71,60,7,white)+pathData('M45 64 H55','none',5)
const jail = rect(10,12,80,75,5,'#7698b8',6)+rect(20,19,60,60,0,'#294060')+
  [25,49,73].map(x=>rect(x-4,17,9,65,2,'#d0e4ef')).join('')+rect(9,9,82,14,4,'#bad0e1',5)+
  rect(9,77,82,14,4,'#bad0e1',5)+rect(33,40,33,27,5,gold,4)+circle(49,52,5,ink)
const siren = pathData('M22 75 L26 44 C29 14 71 14 74 44 L78 75Z',red,6) +
  pathData('M38 48 Q38 36 48 35','none',7,white)+
  pathData('M10 18 L18 26 M50 4 V12 M82 26 L90 18 M7 47 H13 M87 47H93')+
  rect(12,72,76,16,6,'#68819a',6)
const start = pathData('M7 50 L46 14 V33 H93 L81 50 93 67 H46 V86Z',red,6)+
  pathData('M24 49 L38 36','none',5,white)
const house = rect(21,43,58,45,4,'#fff6d9',6) + rect(60,18,13,20,2,'#e98b48',5)+
  rect(42,61,16,25,2,'#52c3ea',5)+pathData('M8 44 L50 10 92 44 82 56 50 31 18 56Z',red,6)
const chart = [0,1,2].map(i=>rect(10+i*29,61-i*14,20,29+i*14,4,
  ['#7ee3cd','#2dc9aa','#13a681'][i],5)).join('')+pathData('M8 45 L32 24 53 31 79 9 M62 9 H79 V25','none',7)
const calendar = rect(10,16,80,73,11,white,6)+pathData('M10 39 V25 Q10 16 20 16 H80 Q90 16 90 25 V39Z',red,6)+
  pathData('M31 8 V26 M69 8 V26','none',7)+[29,50,71].map(x=>circle(x,61,6,ink)).join('')
const book = rect(21,12,65,80,8,'#8edbff',6)+rect(14,7,65,78,8,white,6)+
  pathData('M29 28 H62 M29 45 H62 M29 62 H47','none',6)
const speaker = pathData('M10 33 H27 L53 13 V87 L27 67 H10Z','#fff',0)
const volume = speaker+pathData('M66 34 Q78 50 66 66 M80 20 Q103 50 80 80','none',7,'#fff')
const mute = speaker+pathData('M67 38 L91 62 M91 38 L67 62','none',8,'#fff')
const speed = pathData('M12 22 L38 50 12 78 M52 22 L78 50 52 78','none',13,'#fff')
const gear = Array.from({length:8},(_,i)=>group('rotate('+i*45+' 50 50)',rect(41,4,18,23,5,'#fff'))).join('') +
  circle(50,50,28,'none',16,'#fff')
const cross = pathData('M23 23 L77 77 M23 77 L77 23','none',11,'#fff')
const arrow = pathData('M34 17 L65 50 L34 83','none',13,'#fff')
const crown = pathData('M17 80 L6 29 34 49 50 12 66 49 94 29 83 80Z',gold,6)+
  rect(16,74,68,15,4,'#ffa022',6)+circle(50,55,8,red,4)
const pin = pathData('M50 94 Q16 55 16 37 A34 34 0 0 1 84 37 Q84 55 50 94','#fff',0)+circle(50,36,13,ink)
const key = group('rotate(42 50 50)',pathData('M42 46 H58 V72 H72 V88 H42Z',gold,6)+
  circle(50,31,24,gold,6)+circle(50,31,9,white,5))
const icons = [rect(0,0,100,100,48,'#fff'),circle(50,50,49,'#fff'),...dice,coin,ball,chance,ticket,car,jail,siren,
  start,house,chart,calendar,book,volume,mute,speed,gear,cross,arrow,sparkle,crown,pin,key]
function png(contents,w,h,scale) {
  const svg = `<svg xmlns="http://www.w3.org/2000/svg" width="${w*scale}" height="${h*scale}" viewBox="0 0 ${w} ${h}" stroke-linejoin="round" stroke-linecap="round">${contents}</svg>`
  return new Resvg(svg).render().asPng()
}
const clip = '<defs><clipPath id="bounds"><rect width="100" height="100"/></clipPath></defs>'
const atlas = icons.map((body,i)=>group(`translate(${i%8*100},${Math.floor(i/8)*100})`,
    `<g clip-path="url(#bounds)">${body}</g>`)).join('')
save('Pieces.png',png(clip + atlas,800,400,2))
const bytes = png(group('rotate(-11 50 50) translate(6 6) scale(.88)',dice[3]),100,100,2)
const ico = Buffer.from([0,0,1,0,1,0,200,200,0,0,1,0,32,0,0,0,0,0,22,0,0,0])
ico.writeUInt32LE(bytes.length,14)
save('Richman.ico',Buffer.concat([ico,bytes]))
