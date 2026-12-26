// Optional art build. Uses the same local font subset as the game.
const {Resvg} = require('@resvg/resvg-js')
const {writeFileSync} = require('node:fs')
const path = require('node:path')
const assets = path.join(__dirname,'../Assets')
const letters = (fill,stroke,width,depth) => ['大','富','翁'].map((letter,i)=>{
  const x=122+i*167, y=167+(i===1?-8:0)
  return `<text x="${x}" y="${y+depth}" font-size="${i===1?166:161}" transform="rotate(${i*6-6} ${x} ${y-72})" fill="${fill}" stroke="${stroke}" stroke-width="${width}" text-anchor="middle">${letter}</text>`
}).join('')
const ink='#112f5d'
const svg = `<svg xmlns="http://www.w3.org/2000/svg" width="1160" height="598" viewBox="0 -12 580 299" font-family="RichmanSans" stroke-linejoin="round">
<defs>
<linearGradient id="sun" x2="0" y2="1"><stop stop-color="#fff9bf"/><stop offset=".36" stop-color="#ffe655"/><stop offset=".54" stop-color="#ffcd22"/><stop offset="1" stop-color="#ffac18"/></linearGradient>
<linearGradient id="satin" x2="0" y2="1"><stop stop-color="#ff7648"/><stop offset="1" stop-color="#e92d36"/></linearGradient>
</defs>
${letters('#ffffff','#ffffff',31,16)}
${letters('#ffffff','#ffffff',31,0)}
${letters(ink,ink,24,15)}
${letters(ink,ink,24,2)}
${letters('#dd5e0c','#dd5e0c',4,7)}
${letters('#ffffd7','#ffffd7',2,-2)}
${letters('url(#sun)','url(#sun)',.7,0)}
<g transform="translate(0 23)"><path d="M73 183 Q290 162 507 183 L486 216 502 245 Q289 227 78 245 L94 216 Z" fill="#c6273e" stroke="${ink}" stroke-width="7"/>
<path d="M124 195 Q290 172 456 195 L456 252 Q290 228 124 252Z" stroke="${ink}" stroke-width="8" fill="url(#satin)"/>
<path d="M131 201 Q290 181 449 201" stroke="#ffb33d" stroke-width="4" fill="none"/>
${Array.from('RICHMAN').map((c,j)=>`<text x="${290+(j-3)*39}" y="${229+(j-3)**2*.74}" font-size="42" text-anchor="middle" stroke="#fff9d8" stroke-width="2" fill="#fff9d8">${c}</text>`).join('')}
</g></svg>`
const png=new Resvg(svg,{font:{loadSystemFonts:false,fontFiles:[path.join(assets,'Table.ttf')],defaultFontFamily:'RichmanSans'}}).render().asPng()
writeFileSync(path.join(assets,'Title.png'),png)
