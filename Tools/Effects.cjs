// Dry impacts for the tokens, dice and coin. No samples or music.
const {writeFileSync} = require('node:fs')
const path = require('node:path')
const rate = 44100
let seed = 1337
function noise() {
  seed = (seed * 16807) % 2147483647
  return seed / 1073741824 - 1
}
function effect(name, duration, hits) {
  const length = Math.ceil(rate * duration)
  const data = Buffer.alloc(44 + length * 2)
  data.write('RIFF')
  data.writeUInt32LE(data.length - 8, 4)
  data.write('WAVEfmt ', 8)
  data.writeUInt32LE(16, 16)
  data.writeUInt16LE(1, 20)
  data.writeUInt16LE(1, 22)
  data.writeUInt32LE(rate, 24)
  data.writeUInt32LE(rate * 2, 28)
  data.writeUInt16LE(2, 32)
  data.writeUInt16LE(16, 34)
  data.write('data', 36)
  data.writeUInt32LE(length * 2, 40)
  for(let i=0; i<length; i++) {
    let level = 0
    for (const [at, frequency, decay, gain] of hits) {
      const t = i / rate - at
      if (t < 0) continue
      const a = t * frequency * Math.PI * 2
      const impact = noise() * Math.exp(-t * 430) * .47
      const body = (Math.sin(a) + .38 * Math.sin(a * 2.29) + .14 * Math.sin(a * 3.6)) * Math.exp(-t * decay)
      level += gain * (impact + body)
    }
    data.writeInt16LE(Math.round(Math.tanh(level) * 19000), 44 + i * 2)
  }
  writeFileSync(path.join(__dirname, '../Assets', name + '.wav'), data)
}
effect('Tap', .08, [[0,740,110,.62],[.012,430,115,.42]])
effect('Step', .09, [[0,415,74,.51],[.005,718,140,.4]])
effect('Coin', .39, [[0,3190,35,.36],[.067,2470,23,.42],[.068,3920,29,.28]])
effect('Roll', .47, [0,.036,.089,.12,.16,.21,.25,.28,.33,.35,.37,.401].map(t =>
    [t,680+330*noise(),105,.78-t]))
effect('Land', .18, [[0,285,53,.84],[.004,1030,88,.36],[.025,482,70,.33]])
effect('Build', .51, [[0,224,43,.65],[.033,502,71,.58],[.11,2510,20,.26],[.12,3680,25,.2]])
effect('Flip', .32, Array.from({length:38},(_,i)=>[.003*i,460+220*noise(),355,.15*Math.sin(i*.082)]).concat([[.177,867,91,.36],[.18,366,79,.61]]))
